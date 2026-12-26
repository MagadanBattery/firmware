#pragma once
#include "SafetySupervisor.h"

namespace Magadan {

class HeaterControl {
public:

    void update(const SystemSnapshot& s,
                const HeatPermit& p,
                uint32_t now) {

        // Defense in depth: legacy autonomous mode cannot actuate, even
        // if a caller accidentally constructs an allowed FROST permit.
        if(p.mode!=HeatMode::Manual && p.mode!=HeatMode::ChargePreheat){
            for(unsigned z=0;z<3;++z){duty[z]=0;last_[z]=now;}
            rampActive_=false;lastStep_=now;nextZone_=0;return;
        }
        if(p.graceRemainingMs && p.allowed && p.request.enabled && p.reason==HeatBlock::None){
            // Deliberately do not use a fictitious probe or raise duty.
            // Retain at most the previous duty and the low-power test cap.
            const float maxC=p.graceMaxC;
            unsigned limit=0;
            if(isfinite(maxC) && maxC<25.0f){
                limit=maxC<=20.0f?kLowPowerHeatDuty:
                    unsigned((25.0f-maxC)*51.0f);
                if(limit>kLowPowerHeatDuty)limit=kLowPowerHeatDuty;
            }
            if(limit>p.request.duty)limit=p.request.duty;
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
            !p.request.enabled ||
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

        // Logical request is produced separately; this stage may only
        // reduce it for verified output protection.
        unsigned requested=p.request.duty;
        // Retain the old conservative cell-based power ceiling as an
        // independent cutback; never use BMS to generate the AUTO request.
        if(!p.manualMode){
            const float fraction=(10.0f-p.controlMinimumC)/60.0f;
            unsigned oldLimit=fraction>=1.0f?255u:
                (isfinite(fraction)&&fraction>0.0f?unsigned(fraction*255.0f+0.5f):0u);
            if(oldLimit<kLowPowerHeatDuty)oldLimit=kLowPowerHeatDuty;
            if(requested>oldLimit)requested=oldLimit;
        }
        // Preserve the battery-assist cap with external voltage present. Keep power low when
        // the positive offset guard suggests warmer cells than reported.
        if(!p.manualMode&&(p.onBattery||(p.mode==HeatMode::ChargePreheat&&comp.guardC>0.0f))&&
            requested>kLowPowerHeatDuty)
            requested=kLowPowerHeatDuty;
        const unsigned hottestLimit = t <= 20 ? 255u : unsigned((25 - t) * 51.0f);
        const unsigned target = requested < hottestLimit ? requested : hottestLimit;

        // Safety-induced reductions are immediate. Only an ordinary manual
        // regulator adjustment may step down gradually, inside the unchanged
        // hottest-cell limit. AUTO is unchanged.
        const unsigned safeLimit=hottestLimit;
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
