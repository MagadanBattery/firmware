#pragma once
#include "Telemetry.h"

namespace Magadan {
// SmartPower Automotive: voltage evidence, not proof of charging current.
// The heater's electrical limits are checked separately by SafetySupervisor.
class SourceMonitor {
public:
    static constexpr float kPresentVoltage = 13.60f;

    const char* algorithmName() const { return "VOLTAGE_13_6"; }
    unsigned smartPulseCount() const { return 0; }
    uint32_t fastRecoveries() const { return 0; }
    uint32_t schedulingGaps() const { return gaps_; }
    const char* lastSourceReset() const { return lastReset_; }

    static SourceState detect(const InaState& ina, uint32_t now) {
        if(!ina.fresh || now-ina.sampledMs>1250u ||
           !isfinite(ina.volts[0]) || !isfinite(ina.volts[1]))
            return SourceState::Unknown;
        // Conservative shared bus evidence: each measured point must meet
        // the threshold. No current, SOC, delta, correction or delay.
        return ina.volts[0]>=kPresentVoltage && ina.volts[1]>=kPresentVoltage
            ? SourceState::Present : SourceState::Absent;
    }

    void update(SystemSnapshot& s, uint32_t now) {
        if(seen_ && now-lastUpdate_>1250u)++gaps_;
        seen_=true;
        lastUpdate_=now;
        s.externalSource=detect(s.ina,now);
        if(s.externalSource==SourceState::Unknown)lastReset_="INA_INVALID";
        else if(s.externalSource==SourceState::Absent)lastReset_="SOURCE_ABSENT";
    }
private:
    bool seen_=false;
    uint32_t lastUpdate_=0,gaps_=0;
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
