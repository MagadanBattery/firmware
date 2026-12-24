#include "SafetySupervisor.h"

namespace Magadan {
static bool validTemp(float t) {
    return isfinite(t) && t > -55 && t < 125 && fabsf(t - 85) > 0.001f;
}

void SafetySupervisor::restoreCriticalLatch(HeatBlock reason) {
    // Migrate old transient BMS-data latches. Genuine thermal latches survive reboot.
    criticalLatched_ = reason == HeatBlock::OverTemperature ||
                       reason == HeatBlock::MatHot || reason == HeatBlock::MosHot;
    latchedReason_ = criticalLatched_ ? reason : HeatBlock::None;
    demand_ = reserve_ = sourcePermitLatched_ = false;
}

void SafetySupervisor::requestCriticalReset() { resetRequested_ = true; }

HeatPermit SafetySupervisor::evaluate(const SystemSnapshot& s, uint32_t now) {
    HeatPermit p;
    p.manualMode=s.manualHeat.active(now);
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
    const float control=p.controlMinimumC+comp.guardC;
    // Simple AUTO hysteresis: frost starts heating, +10 C ends it.
    if (control<0.0f) demand_=true;
    if (control>=10.0f) demand_=false;
    p.preheatDemand=demand_;

    // Source recognition is independent of these electrical/thermal checks.
    // Retain original hardware envelope and BMS cell protection. Neither SOC
    // nor instantaneous current is used as a heater or source gate.
    if (!mosValid) return stop(HeatBlock::MosLimits,true);
    if (mosTripped_) return stop(HeatBlock::MosHot,true);
    if (!b.dischargeMosOn) return stop(HeatBlock::DischargeMosOff,true);
    if (!b.baseProfileVerified) return stop(HeatBlock::BmsProfile,true);
    if (!b.cellLimitsApproved) return stop(HeatBlock::CellLimits,true);
    // Retain the prior BMS cell-voltage validation when the fields are available.
    // The verified BMS profile and its hardware protections remain mandatory.
    if (b.cellVoltageLimitsValid &&
        (!isfinite(b.cellMinV) || !isfinite(b.cellMaxV) ||
         !isfinite(b.cellUvpV) || !isfinite(b.cellOvpV) ||
         b.cellUvpV>=b.cellOvpV || b.cellMinV<=b.cellUvpV ||
         b.cellMaxV>=b.cellOvpV))
        return stop(HeatBlock::CellLimits,true);
    const auto& ina=s.ina;
    if (!ina.fresh || now-ina.sampledMs>1250 ||
        !(ina.volts[0]>=11.0f && ina.volts[0]<=14.8f &&
          ina.volts[1]>=11.0f && ina.volts[1]<=14.8f &&
          ina.volts[2]>=3.0f && ina.volts[2]<=5.5f &&
          b.packVoltage>=10.0f && b.packVoltage<=14.6f))
        return stop(HeatBlock::PowerFault,true);

    if (!s.heatingEnabled && !p.manualMode) return stop(HeatBlock::Disabled,true);
    if (s.externalSource==SourceState::Fault) return stop(HeatBlock::PowerFault,true);
    if (p.manualMode) {
        // Timed MANUAL does not require charging, a present source, or
        // AUTO demand. Actual battery and temperature safety remains live.
        p.onBattery=s.externalSource!=SourceState::Present ||
            !isfinite(b.currentA) || b.currentA<0.0f;
        // Reserve conservatively chosen for this starter-battery prototype.
        // SOC is not a substitute for individual cell voltage checks.
        if(p.onBattery && (!isfinite(b.soc) || b.soc<=60.0f || b.soc>100.0f)){
            p.reserve=true;
            return stop(HeatBlock::SocLimit,true);
        }
        if (!b.cellVoltageLimitsValid || !isfinite(b.cellMinV) ||
            b.cellMinV <= fmaxf(3.0f,b.cellUvpV+0.10f))
            return stop(HeatBlock::ManualLowVoltage,true);
        // LF105 is rated for discharge only down to -20 C. At colder
        // readings require confirmed external supply and no observed net
        // discharge; the PWM lease is refreshed only by fresh measurements.
        if (rawMin < -20.0f &&
            (s.externalSource!=SourceState::Present ||
             !isfinite(b.currentA) || b.currentA<0.0f))
            return stop(HeatBlock::ColdDischarge,true);
        if (rawMax+comp.guardC>=25.0f)
            return stop(HeatBlock::ManualTemperature,true);
    } else {
        if (s.externalSource==SourceState::Unknown) return stop(HeatBlock::SourceUnknown,true);
        if (s.externalSource==SourceState::Confirming) return stop(HeatBlock::Confirming,true);
        if (s.externalSource!=SourceState::Present) return stop(HeatBlock::SourceAbsent,true);
    }

    // Recover automatically after a short healthy-data interval. No sticky
    // POWER_FAULT, BMS_DATA, TEMP_INVALID or climate sensor faults.
    if (recoveryPending_) {
        if (!recoveryClock_) { recoveryClock_=true; recoverySince_=now; }
        if (now-recoverySince_<1000) return stop(HeatBlock::RecoveryConfirm);
        recoveryPending_=recoveryClock_=false;
    }
    p.reason=HeatBlock::None;
    p.allowed=p.manualMode || demand_;
    priorAllowed_=p.allowed;
    return p;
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
    }
    return "UNKNOWN";
}
}
