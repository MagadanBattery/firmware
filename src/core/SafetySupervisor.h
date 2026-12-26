#pragma once
#include "Telemetry.h"
#include "HeatRequest.h"

namespace Magadan {
// DEV6: fixed ROM slots, zero-based. Zone order LEFT, RIGHT, BOTTOM.
constexpr uint8_t probeForZone[3] = {1, 0, 3}; // DS2, DS1, DS4
constexpr uint8_t electronicsProbe = 2;         // DS3, monitoring only

// The voltage-correlated offset is a diagnostic estimate, not a sensor.
// All fields including inhibitHeat and guardC are display/diagnostics only.
struct TemperatureCompensation {
    float delta = NAN;
    float correction = NAN;
    float guardC = 0.0f;
    const char* mode = "UNVERIFIED";
    bool inhibitHeat = false;
};

// The two INA channels measure separate points. Validate each bus voltage
// independently; CH1-CH2 is diagnostic-only, never an interlock.
inline bool inaBusVoltageValid(float v) {
    return isfinite(v) && v>=11.0f && v<=14.8f;
}

inline TemperatureCompensation temperatureCompensation(const SystemSnapshot& s,
                                                       uint32_t now) {
    TemperatureCompensation out;
    const auto& b = s.battery;
    const auto& t = s.temperatures;
    const auto& ina = s.ina;
    const float d1=ina.volts[0]-b.packVoltage, d2=ina.volts[1]-b.packVoltage;
    out.delta=fminf(d1,d2); // Lower independent delta, retained for diagnostics.
    const float highDelta=fmaxf(d1,d2);
    // Either positive offset indication still warrants the existing guard.
    const bool suspicious = !b.chargeMosOn && isfinite(highDelta) && highDelta > 0.57f;
    bool valid = b.connected && b.frameFresh && b.frameAgeMs <= 2500 &&
        b.mosValid && t.bmsFresh && t.bmsAgeMs <= 2500 &&
        ina.fresh && now - ina.sampledMs <= 1250 &&
        !b.chargeMosOn && isfinite(b.currentA) && fabsf(b.currentA) <= 0.20f &&
        isfinite(b.packVoltage) && b.packVoltage >= 13.15f && b.packVoltage <= 13.30f &&
        inaBusVoltageValid(ina.volts[0]) && inaBusVoltageValid(ina.volts[1]);
    for (float v : t.bms) valid = valid && isfinite(v);
    if (!valid) {
        // Do not extrapolate the bench calibration to suspicious untested conditions.
        out.inhibitHeat = suspicious;
        return out;
    }
    if (highDelta <= 0.57f) {
        out.correction = 0.0f;
        out.mode = "BASELINE";
    } else {
        // Preserve the conservative additional cutback whenever either point
        // indicates a possible offset, including a mixed/transition observation.
        // Only report the fixed correction when BOTH independently indicate it.
        // 8.2 C is a design margin from bench observations, not a certified bound.
        out.guardC = 8.2f;
        if (out.delta >= 0.67f) {
            out.correction = 7.7f;
            out.mode = "OFFSET_CANDIDATE";
        } else {
            out.mode = "TRANSITION";
        }
    }
    return out;
}
enum class HeatBlock : uint8_t {
    None = 0, Disabled = 1, Ota = 2, ResetLock = 3, BmsOffline = 4, BmsStale = 5,
    BmsProfile = 6, CellCount = 7, BmsTemperature = 8, ProbeCountOrRom = 9,
    ProbeStale = 10, ProbeTemperature = 11, SourceUnknown = 12, SourceAbsent = 13,
    DischargeMosOff = 14, EnvironmentStale = 15, OverTemperature = 16,
    Driver = 17, BatteryData = 18,
    // Value 19 is reserved for a removed legacy fault code.
    PowerFault = 20, SocLimit = 21, Confirming = 22, NoZones = 23, MatHot = 24,
    CellLimits = 25, MosLimits = 26, MosHot = 27, ColdDischarge = 28,
    FaultLatched = 29, RecoveryConfirm = 30, FaultStorage = 31, TempOffsetUnverified = 32, ManualTemperature = 33, ManualLowVoltage = 34, CellVoltageUnknown = 35, SocUnknown = 36
};
// Frost is a retired enum value kept for existing diagnostic record compatibility.
enum class HeatMode : uint8_t { Off, WaitingSource, Frost, ChargePreheat, Manual };
const char* heatModeName(HeatMode mode);
struct HeatPermit {
    HeatMode mode=HeatMode::Off;
    bool allowed = false;
    HeatRequest request; // command policy; not the actuator permission
    HeatBlock reason = HeatBlock::Disabled;
    HeatBlock zone[3] = {};
    float bmsMinimumC = NAN;
    bool preheatDemand = false;
    bool manualMode = false;
    bool reserve = false;
    bool onBattery = false;
};
// Hardware-rating limit, not a charge setpoint. User-confirmed rating.
constexpr float kHeaterMaxVoltage=16.0f;
constexpr uint32_t kPwmWatchdogMs=10000u;
constexpr uint32_t kInaFreshMs=1250u;
inline bool heaterVoltageKnown(const InaState& ina,uint32_t now){
    return ina.fresh && now-ina.sampledMs<=kInaFreshMs &&
        isfinite(ina.volts[0]) && isfinite(ina.volts[1]) &&
        ina.volts[0]>=0.0f && ina.volts[1]>=0.0f;
}
// A stalled controller receives at most a 10-second grant. Timer expiry
// can occur sooner; while the loop runs, conditions are checked every pass.
inline uint32_t heatLeaseMs(const SystemSnapshot& s,const HeatPermit& p,uint32_t now){
    if(!p.allowed || !p.request.enabled || p.reason!=HeatBlock::None ||
       (p.mode!=HeatMode::Manual && p.mode!=HeatMode::ChargePreheat) ||
       s.otaInProgress || s.resetLock || !s.driverReady ||
       !heaterVoltageKnown(s.ina,now) ||
       s.ina.volts[0]>kHeaterMaxVoltage || s.ina.volts[1]>kHeaterMaxVoltage)return 0;
    const auto current=evaluateHeatRequest(s,now);
    if(!current.enabled || current.mode!=p.request.mode || current.duty!=p.request.duty)return 0;
    if(p.manualMode){
        const uint32_t remain=s.manualHeat.remainingMs(now);
        return remain<kPwmWatchdogMs?remain:kPwmWatchdogMs;
    }
    return kPwmWatchdogMs;
}
class SafetySupervisor {
public:
    HeatPermit evaluate(const SystemSnapshot& s,uint32_t nowMs);
};
const char* heatBlockName(HeatBlock b);
}
