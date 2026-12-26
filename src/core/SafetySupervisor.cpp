#include "SafetySupervisor.h"
#include "SourceMonitor.h"

namespace Magadan {
static bool validTemp(float t) {
    return isfinite(t) && t > -55 && t < 125 && fabsf(t - 85) > 0.001f;
}

void SafetySupervisor::restoreCriticalLatch(HeatBlock reason) {
    // Migrate old transient BMS-data latches. Genuine thermal latches survive reboot.
    criticalLatched_ = reason == HeatBlock::OverTemperature ||
                       reason == HeatBlock::MatHot || reason == HeatBlock::MosHot;
    latchedReason_ = criticalLatched_ ? reason : HeatBlock::None;
    reserve_=false;
    lastMode_=HeatMode::Off;
}

void SafetySupervisor::requestCriticalReset() { resetRequested_ = true; }

HeatPermit SafetySupervisor::evaluate(const SystemSnapshot& s, uint32_t now) {
    HeatPermit p;
    p.request=evaluateHeatRequest(s,now);
    p.manualMode=p.request.mode==RequestMode::Manual;
    p.preheatDemand=p.request.mode==RequestMode::Auto&&p.request.enabled;
    p.mode=p.manualMode?HeatMode::Manual:p.request.mode==RequestMode::Off?HeatMode::Off:
        p.request.reason==RequestReason::SourceLow||p.request.reason==RequestReason::SourceUnknown?
        HeatMode::WaitingSource:HeatMode::ChargePreheat;
    if(p.mode!=lastMode_){
        // No heat demand or stale PWM hold is inherited from another mode.
        priorAllowed_=false;
        lastMode_=p.mode;requireRecovery();
    }
    if(evalSeen_ && now-lastEval_>750u) {
        requireRecovery();
        // A loop gap cannot prove sustained overtemperature from a prior sample.
        hotPending_=false;
        for(float& candidate : coldCandidate_)candidate=NAN;
    }
    evalSeen_=true;lastEval_=now;
    const auto& b = s.battery;
    const auto& t = s.temperatures;
    auto stop = [&](HeatBlock reason, bool recover = false) {
        if (recover) requireRecovery();
        p.reason = reason;
        p.graceRemainingMs=0;
        priorAllowed_=false;
        p.criticalLatched = criticalLatched_;
        p.latchedReason = latchedReason_;
        return p;
    };
    const bool reset = resetRequested_;
    resetRequested_ = false;  // A reset request is never silently queued.

    const bool bmsFresh = b.connected && b.frameFresh && b.frameAgeMs <= 2500;
    const bool temperatureFrame=bmsFresh && b.cellCount==4 && t.bmsAgeMs<=2500;
    float values[4];unsigned missing=0, missingIndex=0;
    for(unsigned i=0;i<4;++i){
        values[i]=t.bms[i];
        if(!validTemp(values[i]) || values[i]<-40){++missing;missingIndex=i;}
    }
    bool tempValid=temperatureFrame && t.bmsFresh && t.absentMask==0 && missing==0;
    auto comp=temperatureCompensation(s,now);
    const bool auxCold=(s.boardTempFresh && now-s.boardTempSampleMs<=5000u &&
                        isfinite(s.boardTempC) && s.boardTempC<25.0f) ||
                       (s.environmentFresh && isfinite(s.environmentTemp) && s.environmentTemp<25.0f);
    constexpr uint32_t kGraceMs=1500u;
    const uint32_t lastSampleAge=now-lastCompleteSampleMs_;
    // Only the verified absent-probe sentinel (not an out-of-range hot
    // reading) may borrow the last trusted reading for a very brief hold.
    // No new heating, no PWM increase and no extension from repeated frames.
    if(!tempValid && temperatureFrame && priorAllowed_ && lastCompleteValid_ &&
       missing==1 && t.absentMask==(1u<<missingIndex) &&
       t.bmsRaw[missingIndex]==-2000 && auxCold &&
       lastSampleAge<kGraceMs && !comp.inhibitHeat) {
        values[missingIndex]=lastCompleteTemps_[missingIndex];
        comp.guardC=fmaxf(comp.guardC,lastCompleteGuard_);
        tempValid=true;p.graceRemainingMs=kGraceMs-lastSampleAge;
    }
    if(tempValid && !p.graceRemainingMs && !comp.inhibitHeat){
        lastCompleteValid_=true;lastCompleteSampleMs_=now-t.bmsAgeMs;
        for(unsigned i=0;i<4;++i)lastCompleteTemps_[i]=values[i];
        lastCompleteGuard_=comp.guardC;
    }
    float rawMin=INFINITY,rawMax=-INFINITY;
    for(float cell : values)if(isfinite(cell)){rawMin=fminf(rawMin,cell);rawMax=fmaxf(rawMax,cell);}
    if(tempValid)p.bmsMinimumC=rawMin; // report even while AUTO is waiting for source
    if(p.graceRemainingMs)p.graceMaxC=rawMax+comp.guardC;
    const bool tempUsable=tempValid && !comp.inhibitHeat;
    if (!tempUsable) for (float& candidate : coldCandidate_) candidate=NAN;
    const bool mosLimits=isfinite(b.mosTripC) && isfinite(b.mosRecoveryC) &&
                         b.mosTripC>b.mosRecoveryC;
    const bool mosValid=bmsFresh && b.mosValid && isfinite(b.mosC) && mosLimits;

    // Never filter away a high reading: stop heating at once.
    // Only a sustained cell overtemperature is persisted. A lone bad sample
    // causes a temporary stop, not an NVS latch.
    const bool hot=tempValid && (rawMax>=40.0f || rawMax+comp.guardC>=40.0f);
    // A conservative estimated offset can stop heating immediately, but
    // must not create a persistent real-overheat latch by itself.
    if (tempValid && rawMax>=40.0f) {
        if (!hotPending_) { hotPending_=true; hotSince_=now; }
        if (now-hotSince_>=3000) {
            criticalLatched_=true;
            latchedReason_=HeatBlock::OverTemperature;
        }
    } else hotPending_=false;
    if (mosValid) {
        if (b.mosC>=b.mosTripC) mosTripped_=true;
        if (b.mosC<=b.mosRecoveryC) mosTripped_=false;
    }

    // Manual reset is allowed without current or external power and without
    // a 60-second countdown, but never overrides an active thermal fault.
    if (reset && tempUsable && !hot && rawMax+comp.guardC<=35.0f &&
        mosValid && b.mosC<=b.mosRecoveryC) {
        criticalLatched_=false;
        latchedReason_=HeatBlock::None;
        hotPending_=false;
    }
    if (hot) return stop(HeatBlock::OverTemperature,true);
    if (criticalLatched_) return stop(HeatBlock::FaultLatched,true);
    if (!s.faultStorageReady) return stop(HeatBlock::FaultStorage,true);
    if (s.otaInProgress) return stop(HeatBlock::Ota,true);
    if (s.resetLock) return stop(HeatBlock::ResetLock,true);
    if (!s.driverReady) return stop(HeatBlock::Driver,true);
    // AUTO never becomes autonomous battery heating when the engine stops.
    // Thermal faults above still take precedence over a mode/status message.
    if(p.mode==HeatMode::WaitingSource)
        return stop(p.request.reason==RequestReason::SourceLow?HeatBlock::SourceAbsent:
                    HeatBlock::SourceUnknown,true);
    if (!b.connected) return stop(HeatBlock::BmsOffline,true);
    if (!bmsFresh) return stop(HeatBlock::BmsStale,true);
    if (b.cellCount!=4) return stop(HeatBlock::CellCount,true);
    if (!tempValid) return stop(HeatBlock::BmsTemperature,true);
    if (comp.inhibitHeat) return stop(HeatBlock::TempOffsetUnverified,true);

    // One implausible downward jump must not raise heater power. Hold each
    // previous accepted value until a new colder value is consistent for 3 s.
    // Raw telemetry and all high-temperature checks remain untouched.
    for (unsigned i=0;i<4;++i) {
        const float v=values[i];
        if (!coldFilterReady_ || v>=filtered_[i]-2.0f) {
            filtered_[i]=v;
            coldCandidate_[i]=NAN;
        } else if (!isfinite(coldCandidate_[i]) || fabsf(v-coldCandidate_[i])>1.0f) {
            coldCandidate_[i]=v;
            coldSince_[i]=now;
        } else if (now-coldSince_[i]>=3000) {
            filtered_[i]=v;
            coldCandidate_[i]=NAN;
        }
    }
    coldFilterReady_=true;
    p.bmsMinimumC=rawMin;
    p.controlMinimumC=filtered_[0];
    for (float cell : filtered_) p.controlMinimumC=fminf(p.controlMinimumC,cell);
    // Source recognition is independent of these electrical/thermal checks.
    // The hardware protection profile is read-only and actual temperature,
    // voltage, MOS state and driver safety still apply to every mode.
    if (!mosValid) return stop(HeatBlock::MosLimits,true);
    if (mosTripped_) return stop(HeatBlock::MosHot,true);
    if (!b.dischargeMosOn) return stop(HeatBlock::DischargeMosOff,true);
    if (!b.baseProfileVerified) return stop(HeatBlock::BmsProfile,true);
    if (!b.cellLimitsApproved) return stop(HeatBlock::CellLimits,true);
    const bool liveCellV=isfinite(b.cellMinV)&&isfinite(b.cellMaxV)&&
        b.cellMinV>0.0f&&b.cellMaxV>=b.cellMinV;
    if(b.cellVoltageLimitsValid){
        if(!isfinite(b.cellUvpV)||!isfinite(b.cellOvpV)||b.cellUvpV>=b.cellOvpV)
            return stop(HeatBlock::CellLimits,true);
        // Missing raw voltage is a recoverable wait, not a real low-voltage
        // cutoff. In a timed session this must not silently cancel the timer.
        if(!liveCellV)return stop(HeatBlock::CellVoltageUnknown,true);
        if(b.cellMinV<=b.cellUvpV)
            return stop(p.manualMode?HeatBlock::ManualLowVoltage:HeatBlock::CellLimits,true);
        if(b.cellMaxV>=b.cellOvpV)return stop(HeatBlock::CellLimits,true);
    }
    const auto& ina=s.ina;
    if (!ina.fresh || now-ina.sampledMs>1250 ||
        !(ina.volts[0]>=11.0f && ina.volts[0]<=14.8f &&
          ina.volts[1]>=11.0f && ina.volts[1]<=14.8f &&
          ina.volts[2]>=3.0f && ina.volts[2]<=5.5f &&
          b.packVoltage>=10.0f && b.packVoltage<=14.6f))
        return stop(HeatBlock::PowerFault,true);

    // A detected source is voltage evidence, not proof of net charging.
    // Preserve the existing reserve while the battery actually discharges.
    const bool externalNoDischarge=s.externalSource==SourceState::Present&&
        ina.volts[0]>=SourceMonitor::kPresentVoltage&&ina.volts[1]>=SourceMonitor::kPresentVoltage&&
        isfinite(b.currentA)&&b.currentA>=0.0f;
    const bool socKnown=isfinite(b.soc)&&b.soc>=0.0f&&b.soc<=100.0f;
    // Once the battery reaches the reserve, do not restart on a rounding
    // fluctuation. Clear only when external power is confirmed without net
    // discharge and SOC has genuinely recovered above the floor.
    if(externalNoDischarge&&socKnown&&b.soc>60.0f)reserve_=false;
    if(!externalNoDischarge&&socKnown&&b.soc<=60.0f)reserve_=true;
    p.onBattery=p.mode!=HeatMode::Off&&!externalNoDischarge;
    p.reserve=p.onBattery&&(reserve_||(socKnown&&b.soc<=60.0f));

    if(p.mode==HeatMode::Off)return stop(HeatBlock::Disabled,true);
    if(s.externalSource==SourceState::Fault)return stop(HeatBlock::PowerFault,true);
    if(p.mode==HeatMode::ChargePreheat&&!p.request.enabled){
        switch(p.request.reason){
            case RequestReason::SocUnknown:return stop(HeatBlock::SocUnknown,true);
            case RequestReason::SocLow:return stop(HeatBlock::SocLimit,true);
            case RequestReason::EnvUnknown:return stop(HeatBlock::EnvironmentStale,true);
            case RequestReason::EnvWarm:return stop(HeatBlock::None,true);
            default:return stop(HeatBlock::SourceUnknown,true);
        }
    }

    if(p.mode==HeatMode::ChargePreheat&&!validTemp(s.environmentTemp))
        return stop(HeatBlock::EnvironmentStale,true);
    const bool requested=p.request.enabled;
    if(requested){
        // MANUAL ignores AUTO demand and charging/charge-MOS status.
        // Any actual net discharge (including uncertain source) is limited
        // to the 60% reserve and requires fresh, measured cell voltages.
        if(p.onBattery&&!socKnown)return stop(HeatBlock::SocUnknown,true);
        if(p.onBattery&&reserve_)return stop(HeatBlock::SocLimit,true);
        if(p.onBattery||p.manualMode){
            if(!liveCellV)return stop(HeatBlock::CellVoltageUnknown,true);
            const float floor=b.cellVoltageLimitsValid?fmaxf(3.0f,b.cellUvpV+0.10f):3.0f;
            if(b.cellMinV<=floor)return stop(HeatBlock::ManualLowVoltage,true);
            if(b.cellMaxV>3.65f)return stop(HeatBlock::CellLimits,true);
        }
        // LF105 discharge limit is -20 C, also when AUTO runs off battery.
        if(rawMin < -20.0f&&!externalNoDischarge)
            return stop(HeatBlock::ColdDischarge,true);
        if(p.manualMode&&rawMax+comp.guardC>=25.0f)
            return stop(HeatBlock::ManualTemperature,true);
    }

    // Recover automatically after a short healthy-data interval. No sticky
    // POWER_FAULT, BMS_DATA, TEMP_INVALID or climate sensor faults.
    if (recoveryPending_) {
        if (!recoveryClock_) { recoveryClock_=true; recoverySince_=now; }
        if (now-recoverySince_<1000) return stop(HeatBlock::RecoveryConfirm);
        recoveryPending_=recoveryClock_=false;
    }
    p.reason=HeatBlock::None;
    p.allowed=requested;
    priorAllowed_=p.allowed;
    return p;
}

const char* heatModeName(HeatMode mode){
    switch(mode){
        case HeatMode::Off:return "OFF";
        case HeatMode::WaitingSource:return "WAIT_SOURCE";
        case HeatMode::Frost:return "FROST";
        case HeatMode::ChargePreheat:return "CHARGE_PREHEAT";
        case HeatMode::Manual:return "MANUAL";
    }
    return "UNKNOWN";
}
const char* heatBlockName(HeatBlock b) {
    switch (b) {
        case HeatBlock::None: return "NONE"; case HeatBlock::Disabled: return "DISABLED";
        case HeatBlock::Ota: return "OTA"; case HeatBlock::ResetLock: return "RESET_LOCK";
        case HeatBlock::BmsOffline: return "BMS_OFFLINE"; case HeatBlock::BmsStale: return "BMS_STALE";
        case HeatBlock::BmsProfile: return "BMS_PROFILE"; case HeatBlock::CellLimits: return "CELL_LIMITS";
        case HeatBlock::MosLimits: return "MOS_LIMITS_UNVERIFIED"; case HeatBlock::MosHot: return "MOS_HOT";
        case HeatBlock::ColdDischarge: return "COLD_DISCHARGE"; case HeatBlock::CellCount: return "CELL_COUNT";
        case HeatBlock::BmsTemperature: return "BMS_TEMP_INVALID"; case HeatBlock::ProbeCountOrRom: return "PROBE_ROM_UNVERIFIED";
        case HeatBlock::ProbeStale: return "PROBE_STALE"; case HeatBlock::ProbeTemperature: return "PROBE_TEMP_INVALID";
        case HeatBlock::SourceUnknown: return "SOURCE_UNKNOWN"; case HeatBlock::SourceAbsent: return "SOURCE_ABSENT";
        case HeatBlock::DischargeMosOff: return "DISCHARGE_MOS_OFF"; case HeatBlock::EnvironmentStale: return "ENV_STALE";
        case HeatBlock::OverTemperature: return "OVER_TEMPERATURE"; case HeatBlock::Driver: return "PWM_FAULT";
        case HeatBlock::BatteryData: return "BMS_DATA";
        case HeatBlock::PowerFault: return "POWER_FAULT"; case HeatBlock::SocLimit: return "SOC_LIMIT";
        case HeatBlock::Confirming: return "CONFIRMING"; case HeatBlock::NoZones: return "NO_ZONES";
        case HeatBlock::MatHot: return "MAT_HOT"; case HeatBlock::FaultLatched: return "FAULT_LATCHED";
        case HeatBlock::RecoveryConfirm: return "RECOVERY_CONFIRM";
        case HeatBlock::FaultStorage: return "FAULT_STORAGE";
        case HeatBlock::TempOffsetUnverified: return "TEMP_OFFSET_UNVERIFIED";
        case HeatBlock::ManualTemperature: return "MANUAL_TEMPERATURE";
        case HeatBlock::ManualLowVoltage: return "MANUAL_LOW_VOLTAGE";
        case HeatBlock::CellVoltageUnknown: return "CELL_VOLTAGE_UNKNOWN";
        case HeatBlock::SocUnknown: return "SOC_UNKNOWN";
    }
    return "UNKNOWN";
}
}
