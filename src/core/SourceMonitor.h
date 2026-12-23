#pragma once
#include "Telemetry.h"

namespace Magadan {
// SmartPower Automotive: voltage evidence, not proof of charging current.
// The heater's electrical limits are checked separately by SafetySupervisor.
class SourceMonitor {
public:
    static constexpr float kPresentVoltage = 13.80f;
    static constexpr float kAbsentVoltage = 13.60f;
    static constexpr uint32_t kPresentConfirmMs = 1500;
    static constexpr uint32_t kAbsentConfirmMs = 10000;

    const char* algorithmName() const { return "AUTOMOTIVE"; }
    unsigned smartPulseCount() const { return 0; }
    uint32_t fastRecoveries() const { return 0; }
    uint32_t schedulingGaps() const { return gaps_; }
    const char* lastSourceReset() const { return lastReset_; }

    void update(SystemSnapshot& s, uint32_t now) {
        const auto& ina = s.ina;
        const bool gap=seen_ && now-lastUpdate_>1250;
        if (gap) {
            ++gaps_;
            // A fresh high sample after a loop stall still means voltage is
            // present. Do not earn pending confirmation across a time gap.
            pending_=Direction::None;
        }
        seen_=true;
        lastUpdate_=now;
        if (!ina.fresh || now-ina.sampledMs>1250 ||
            !isfinite(ina.volts[0]) || !isfinite(ina.volts[1])) {
            known_=present_=false;
            pending_=Direction::None;
            lastReset_="INA_INVALID";
            s.externalSource=SourceState::Unknown;
            return;
        }

        // Both existing bus channels must see voltage. No BMS current, SOC,
        // charge MOS, BMS delta or upper voltage threshold in source detection.
        Direction candidate=Direction::None;
        if (ina.volts[0]>=kPresentVoltage && ina.volts[1]>=kPresentVoltage)
            candidate=Direction::Present;
        else if (ina.volts[0]<=kAbsentVoltage && ina.volts[1]<=kAbsentVoltage)
            candidate=Direction::Absent;
        else if (ina.volts[0]<=kAbsentVoltage || ina.volts[1]<=kAbsentVoltage)
            // One channel has lost voltage evidence; do not hold PRESENT forever.
            candidate=Direction::Absent;

        if (gap && candidate==Direction::Absent) {
            known_=present_=false;  // no stale high permit after a gap with low voltage
            lastReset_="LOOP_GAP_LOW";
        }
        if (candidate==Direction::None ||
            (known_ && (candidate==Direction::Present)==present_)) {
            pending_=Direction::None;
        } else {
            if (pending_!=candidate) { pending_=candidate; since_=now; }
            const uint32_t interval=candidate==Direction::Present?kPresentConfirmMs:kAbsentConfirmMs;
            if (now-since_>=interval) {
                known_=true;
                present_=candidate==Direction::Present;
                pending_=Direction::None;
                if (!present_) lastReset_="SOURCE_ABSENT";
            }
        }
        s.externalSource=known_?(present_?SourceState::Present:SourceState::Absent):
                         pending_!=Direction::None?SourceState::Confirming:SourceState::Unknown;
    }
private:
    enum class Direction : uint8_t { None, Present, Absent };
    Direction pending_=Direction::None;
    bool seen_=false, known_=false, present_=false;
    uint32_t since_=0,lastUpdate_=0,gaps_=0;
    const char* lastReset_="BOOT";
};

inline const char* sourceName(SourceState state) {
    switch (state) {
        case SourceState::Absent: return "ABSENT";
        case SourceState::Present: return "PRESENT";
        case SourceState::Confirming: return "CONFIRMING";
        case SourceState::Fault: return "FAULT";
        default: return "UNKNOWN";
    }
}
}
