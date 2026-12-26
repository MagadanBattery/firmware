#include "SafetySupervisor.h"
#include "SourceMonitor.h"

namespace Magadan {

HeatPermit SafetySupervisor::evaluate(const SystemSnapshot& s, uint32_t now) {
    HeatPermit p;
    p.request=evaluateHeatRequest(s,now);
    p.manualMode=p.request.mode==RequestMode::Manual;
    p.preheatDemand=p.request.mode==RequestMode::Auto&&p.request.enabled;
    p.mode=p.manualMode?HeatMode::Manual:p.request.mode==RequestMode::Off?HeatMode::Off:
        p.request.reason==RequestReason::SourceLow||p.request.reason==RequestReason::SourceUnknown?
        HeatMode::WaitingSource:HeatMode::ChargePreheat;

    // BMS/probes/compensation/old NVS fault state are telemetry only.
    if(s.temperatures.bmsFresh && s.temperatures.absentMask==0){
        float lowest=INFINITY;
        bool complete=true;
        for(float t:s.temperatures.bms){
            if(!isfinite(t)){complete=false;break;}
            lowest=fminf(lowest,t);
        }
        if(complete)p.bmsMinimumC=lowest;
    }
    const auto stop=[&](HeatBlock reason){p.reason=reason;return p;};
    if(s.otaInProgress)return stop(HeatBlock::Ota);
    if(s.resetLock)return stop(HeatBlock::ResetLock);
    if(!s.driverReady)return stop(HeatBlock::Driver);
    if(p.mode==HeatMode::Off)return stop(HeatBlock::Disabled);

    // Independent heater supply ceiling. A missing measurement cannot
    // establish that the voltage is within the confirmed hardware rating.
    // CH3 is an electronics rail, not a heater bus.
    const bool voltageKnown=heaterVoltageKnown(s.ina,now);
    if(!voltageKnown)return stop(p.mode==HeatMode::WaitingSource?
        HeatBlock::SourceUnknown:HeatBlock::PowerFault);
    if(s.ina.volts[0]>kHeaterMaxVoltage || s.ina.volts[1]>kHeaterMaxVoltage)
        return stop(HeatBlock::PowerFault);

    const auto source=SourceMonitor::detect(s.ina,now);
    p.onBattery=source!=SourceState::Present;
    if(p.request.mode==RequestMode::Auto && !p.request.enabled){
        switch(p.request.reason){
            case RequestReason::SourceLow:return stop(HeatBlock::SourceAbsent);
            case RequestReason::SourceUnknown:return stop(HeatBlock::SourceUnknown);
            case RequestReason::SocLow:return stop(HeatBlock::SocLimit);
            case RequestReason::SocUnknown:return stop(HeatBlock::SocUnknown);
            case RequestReason::EnvUnknown:return stop(HeatBlock::EnvironmentStale);
            case RequestReason::EnvWarm:
            case RequestReason::None:return stop(HeatBlock::None);
            default:return stop(HeatBlock::Disabled);
        }
    }
    // Required hardware prerequisites: independently tested mat thermal
    // switches and BMS power-path protection. No firmware commands to BMS.
    p.reason=HeatBlock::None;
    p.allowed=p.request.enabled;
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
