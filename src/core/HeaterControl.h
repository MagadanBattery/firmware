#pragma once
#include "SafetySupervisor.h"

namespace Magadan {

class HeaterControl {
public:

    void update(const SystemSnapshot& s,
                const HeatPermit& p,
                uint32_t now) {

        if(p.graceRemainingMs && p.allowed && p.reason==HeatBlock::None){
            // Deliberately do not use a fictitious probe or raise duty.
            // Retain at most the previous duty and the low-power test cap.
            const float maxC=p.graceMaxC;
            unsigned limit=0;
            if(isfinite(maxC) && maxC<25.0f){
                limit=maxC<=20.0f?ManualHeatTimer::maxDuty:
                    unsigned((25.0f-maxC)*51.0f);
                if(limit>ManualHeatTimer::maxDuty)limit=ManualHeatTimer::maxDuty;
            }
            if(p.manualMode&&limit>s.manualHeat.requestedDuty())limit=s.manualHeat.requestedDuty();
            for(unsigned z=0;z<3;++z){
                if(p.zone[z]!=HeatBlock::None)duty[z]=0;
                else if(duty[z]>limit)duty[z]=limit;
                last_[z]=now;
            }
            lastStep_=now;return;
        }
        float t = s.temperatures.bms[0];
        bool valid = isfinite(t);

        for (float cell : s.temperatures.bms) {
            valid = valid && isfinite(cell);
            if (cell > t) t = cell;
        }

        const auto comp = temperatureCompensation(s, now);
        t += comp.guardC;  // Positive-only cutback; never raise PWM.

        // Immediate global shutdown.
        if (!p.allowed ||
            p.reason != HeatBlock::None ||
            !valid ||
            comp.inhibitHeat ||
            t >= 25) {

            for (unsigned z = 0; z < 3; ++z) {
                duty[z] = 0;
                last_[z] = now;
            }

            rampActive_ = false;
            lastStep_ = now;
            nextZone_ = 0;
            return;
        }

        // Start a new controlled heating cycle.
        if (!rampActive_) {

            rampActive_ = true;
            lastStep_ = p.manualMode ? now-350u : now;
            nextZone_ = 0;

            for (unsigned z = 0; z < 3; ++z)
                last_[z] = p.manualMode ? now-1000u : now;
        }

        // AUTO: -50 C -> 255, +10 C -> 0. MANUAL is a timed prototype
        // test capped at 25% duty; it still obeys the hottest-cell cutback.
        const float core = p.controlMinimumC +
            (p.mode==HeatMode::ChargePreheat ? 0.0f : comp.guardC);
        const float fraction = (10.0f - core) / 60.0f;
        unsigned requested = p.manualMode ? s.manualHeat.requestedDuty() :
            (!isfinite(core) || fraction <= 0.0f ? 0u :
            (fraction >= 1.0f ? 255u : unsigned(fraction * 255.0f + 0.5f)));
        // A very small duty near +10 C can stall charge preheat indefinitely.
        // Use the existing low-power test duty as a minimum until the actual
        // BMS warm threshold is reached; retain hottest-cell cutback below.
        if(p.mode==HeatMode::ChargePreheat&&requested<ManualHeatTimer::maxDuty)
            requested=ManualHeatTimer::maxDuty;
        // New frost mode may run from the battery. Also keep power low when
        // the positive offset guard suggests warmer cells than reported.
        if((p.onBattery||(p.mode==HeatMode::ChargePreheat&&comp.guardC>0.0f))&&
            requested>ManualHeatTimer::maxDuty)
            requested=ManualHeatTimer::maxDuty;
        const unsigned hottestLimit = t <= 20 ? 255u : unsigned((25 - t) * 51.0f);
        const unsigned target = requested < hottestLimit ? requested : hottestLimit;

        // Safety-induced reductions are immediate. Only an ordinary manual
        // regulator adjustment may step down gradually, inside the unchanged
        // hottest-cell and manual power ceilings. AUTO is unchanged.
        const unsigned safeLimit=p.manualMode && hottestLimit>ManualHeatTimer::maxDuty?
            ManualHeatTimer::maxDuty:hottestLimit;
        for (unsigned z = 0; z < 3; ++z) {

            if (p.zone[z] != HeatBlock::None) {
                duty[z] = 0;
                last_[z] = now;
            }
            else if (p.manualMode && duty[z]>safeLimit) {
                duty[z]=safeLimit;
            }
            else if (!p.manualMode && duty[z] > target) {
                duty[z] = target;
            }
        }

        // Separate ordinary manual increases and decreases between zones.
        if (now - lastStep_ < 350)
            return;

        for (unsigned i = 0; i < 3; ++i) {

            const unsigned z =
                (nextZone_ + i) % 3;

            if (p.zone[z] != HeatBlock::None ||
                duty[z] == target || (!p.manualMode && duty[z]>target) ||
                now - last_[z] < 1000) {
                continue;
            }

            if(duty[z]<target){
                const unsigned next=duty[z]+8u;
                duty[z]=next<target?next:target;
            }else{
                // Faster than the up-ramp; no delay for a protective stop.
                const unsigned next=duty[z]>16u?duty[z]-16u:0u;
                duty[z]=next>target?next:target;
            }

            last_[z] = now;
            lastStep_ = now;
            nextZone_ = (z + 1) % 3;

            // Increase only one heater per step.
            break;
        }
    }

    uint8_t duty[3] = {};

private:

    uint32_t last_[3] = {};
    uint32_t lastStep_ = 0;
    uint8_t nextZone_ = 0;
    bool rampActive_ = false;
};

}
