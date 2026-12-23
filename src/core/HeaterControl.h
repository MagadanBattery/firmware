#pragma once
#include "SafetySupervisor.h"

namespace Magadan {

class HeaterControl {
public:

    void update(const SystemSnapshot& s,
                const HeatPermit& p,
                uint32_t now) {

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
            lastStep_ = now;
            nextZone_ = 0;

            for (unsigned z = 0; z < 3; ++z)
                last_[z] = now;
        }

        // Requested linear curve on the coldest BMS channel: -50 C -> 255,
        // +15 C -> 0. The independent raw-temperature checks still apply.
        // Full 8-bit PWM range. Preserve the hottest-cell cutback.
        const float core = p.controlMinimumC + comp.guardC;
        const float fraction = (15.0f - core) / 65.0f;
        const unsigned requested = !isfinite(core) || fraction <= 0.0f ? 0u :
            (fraction >= 1.0f ? 255u : unsigned(fraction * 255.0f + 0.5f));
        const unsigned hottestLimit = t <= 20 ? 255u : unsigned((25 - t) * 51.0f);
        const unsigned target = requested < hottestLimit ? requested : hottestLimit;

        // All power reductions remain immediate.
        for (unsigned z = 0; z < 3; ++z) {

            if (p.zone[z] != HeatBlock::None) {
                duty[z] = 0;
                last_[z] = now;
            }
            else if (duty[z] > target) {
                duty[z] = target;
            }
        }

        // Separate increases between the three zones.
        if (now - lastStep_ < 350)
            return;

        for (unsigned i = 0; i < 3; ++i) {

            const unsigned z =
                (nextZone_ + i) % 3;

            if (p.zone[z] != HeatBlock::None ||
                duty[z] >= target ||
                now - last_[z] < 1000) {
                continue;
            }

            const unsigned next = duty[z] + 8;

            duty[z] =
                next < target ? next : target;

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
