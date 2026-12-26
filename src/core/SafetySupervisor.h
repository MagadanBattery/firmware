#pragma once
#include "Telemetry.h"
#include "HeatRequest.h"

namespace Magadan {
// DEV6: fixed ROM slots, zero-based. Zone order LEFT, RIGHT, BOTTOM.
constexpr uint8_t probeForZone[3] = {1, 0, 3}; // DS2, DS1, DS4
constexpr uint8_t electronicsProbe = 2;         // DS3, monitoring only

// The voltage-correlated offset is a diagnostic estimate, not a sensor.
// Only a positive auxiliary heating limit may use it.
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
    float controlMinimumC = NAN; // conservative filtered minimum; raw data stays unchanged
    bool preheatDemand = false;
    bool manualMode = false;
    // Brief hold for one missing sensor, not a reconstructed measurement.
    uint32_t graceRemainingMs=0;
    float graceMaxC=NAN;
    bool reserve = false;
    bool onBattery = false;
    bool criticalLatched = false;
    HeatBlock latchedReason = HeatBlock::None;
    uint32_t faultStableMs = 0;
};
class SafetySupervisor {
public:
    HeatPermit evaluate(const SystemSnapshot& s, uint32_t nowMs);
    void restoreCriticalLatch(HeatBlock reason);
    void requestCriticalReset();
    // Any interrupted measurement/actuator cycle must requalify before heating.
    void requireRecovery() { recoveryPending_=true; recoveryClock_=false; }
    bool criticalLatched() const { return criticalLatched_; }
    HeatBlock latchedReason() const { return latchedReason_; }
private:
    bool reserve_ = false;
    HeatMode lastMode_=HeatMode::Off;
    bool mosTripped_ = false;
    bool tripped_[3] = {};
    bool criticalLatched_ = false, resetRequested_ = false;
    bool wasGloballyValid_ = false, recoveringGlobal_ = false;
    HeatBlock latchedReason_ = HeatBlock::None;
    uint32_t faultStableSince_ = 0, globalStableSince_ = 0;
    uint32_t lastProbeSequence_[3] = {};
    uint8_t goodProbeSamples_[3] = {};
    bool coldFilterReady_ = false, hotPending_ = false;
    float filtered_[4] = {NAN,NAN,NAN,NAN};
    float coldCandidate_[4] = {NAN,NAN,NAN,NAN};
    uint32_t coldSince_[4] = {};
    uint32_t hotSince_ = 0;
    bool priorAllowed_=false, lastCompleteValid_=false;
    uint32_t lastCompleteSampleMs_=0;
    float lastCompleteTemps_[4]={NAN,NAN,NAN,NAN},lastCompleteGuard_=0;
    bool evalSeen_ = false;
    uint32_t lastEval_ = 0;
    bool recoveryPending_ = true;
    bool recoveryClock_ = false;
    uint32_t recoverySince_ = 0;
};
const char* heatBlockName(HeatBlock b);
}
