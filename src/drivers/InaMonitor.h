#pragma once
#include <Wire.h>
#include "../core/Telemetry.h"

namespace Magadan {
class InaMonitor {
public:
    void update(InaState& out, uint32_t now) {
        if (now - last_ < 250) return;
        last_ = now;
        out = InaState{};
        uint16_t value;
        if (!readReg(0xfe, value) || value != 0x5449 ||
            !readReg(0xff, value) || value != 0x3220 ||
            !readReg(0, value) || value != 0x7127 ||
            !readReg(0x0f, value) || !(value & 1)) return;

        InaState sample;
        for (uint8_t i = 0; i < 3; ++i) {
            if (!readReg(2 + 2*i, value) || (value & 0x8007) || value > 26000) return;
            sample.volts[i] = (value >> 3) * 0.008f;
        }
        sample.sampledMs = now;
        sample.fresh = true;
        out = sample;
    }
private:
    uint32_t last_ = 0;
    static bool readReg(uint8_t reg, uint16_t& value) {
        constexpr uint8_t address = 0x40;
        Wire.beginTransmission(address);
        if (Wire.write(reg) != 1 || Wire.endTransmission(false) != 0 ||
            Wire.requestFrom(address, size_t(2)) != 2) return false;
        int hi = Wire.read(), lo = Wire.read();
        if (hi < 0 || lo < 0) return false;
        value = (hi << 8) | lo;
        return true;
    }
};
}
