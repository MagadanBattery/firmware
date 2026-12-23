#pragma once
#include "Telemetry.h"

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

// Only extend agreement in the observed automotive high-offset case. Both
// channels must still positively identify the SAME offset category. A 150 mV
// limit covers the observed 128 mV difference (INA3221 has an 8 mV bus LSB).
// This is not a relaxation of the independent absolute voltage limits.
inline bool offsetChannelsAgree(const SystemSnapshot& s) {
    const float a=s.ina.volts[0], b=s.ina.volts[1];
    if (!isfinite(a) || !isfinite(b)) return false;
    const float difference=fabsf(a-b);
    if (difference<=0.10f) return true;
    const float lo=fminf(a,b), hi=fmaxf(a,b);
    return difference<=0.15f && s.externalSource==SourceState::Present &&
        lo>=13.8f && hi<=14.8f &&
        lo-s.battery.packVoltage>=0.67f && hi-s.battery.packVoltage<=1.50f;
}

inline TemperatureCompensation temperatureCompensation(const SystemSnapshot& s,
                                                       uint32_t now) {
    TemperatureCompensation out;
    const auto& b = s.battery;
    const auto& t = s.temperatures;
    const auto& ina = s.ina;
    out.delta = fminf(ina.volts[0], ina.volts[1]) - b.packVoltage;
    const bool suspicious = !b.chargeMosOn && isfinite(out.delta) && out.delta > 0.57f;
    bool valid = b.connected && b.frameFresh && b.frameAgeMs <= 2500 &&
        b.mosValid && t.bmsFresh && t.bmsAgeMs <= 2500 &&
        ina.fresh && now - ina.sampledMs <= 1250 &&
        !b.chargeMosOn && isfinite(b.currentA) && fabsf(b.currentA) <= 0.20f &&
        isfinite(b.packVoltage) && b.packVoltage >= 13.15f && b.packVoltage <= 13.30f &&
        isfinite(ina.volts[0]) && isfinite(ina.volts[1]) &&
        offsetChannelsAgree(s) &&
        ina.volts[0] >= 11.0f && ina.volts[1] >= 11.0f &&
        ina.volts[0] <= 14.8f && ina.volts[1] <= 14.8f;
    for (float v : t.bms) valid = valid && isfinite(v);
    if (!valid) {
        // Do not extrapolate the bench calibration to suspicious untested conditions.
        out.inhibitHeat = suspicious;
        return out;
    }
    if (out.delta <= 0.57f) {
        out.correction = 0.0f;
        out.mode = "BASELINE";
    } else {
        // Conservative additional cutback even within the ambiguous transition band.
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
    FaultLatched = 29, RecoveryConfirm = 30, FaultStorage = 31, TempOffsetUnverified = 32
};
struct HeatPermit {
    bool allowed = false;
    HeatBlock reason = HeatBlock::Disabled;
    HeatBlock zone[3] = {};
    float bmsMinimumC = NAN;
    float controlMinimumC = NAN; // conservative filtered minimum; raw data stays unchanged
    bool preheatDemand = false;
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
    bool criticalLatched() const { return criticalLatched_; }
    HeatBlock latchedReason() const { return latchedReason_; }
private:
    bool demand_ = false;
    bool reserve_ = false;
    bool sourcePermitLatched_ = false;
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
    bool recoveryPending_ = true;
    bool recoveryClock_ = false;
    uint32_t recoverySince_ = 0;
};
const char* heatBlockName(HeatBlock b);
}
