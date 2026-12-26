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
            !readReg(0x0f, value) || !(value & 1)) { retryBus(now); return; }

        InaState sample;
        for (uint8_t i = 0; i < 3; ++i) {
            if (!readReg(2 + 2*i, value) || (value & 0x8007) || value > 26000) {
                if(i<2){retryBus(now);return;} // CH1 and CH2 are heater buses
                continue; // CH3 diagnostic rail may be unavailable
            }
            sample.volts[i] = (value >> 3) * 0.008f;
        }
        sample.sampledMs = now;
        sample.fresh = true;
        out = sample;
        failures_=0;
    }
private:
    uint32_t last_ = 0, lastRecovery_=0;
    uint8_t failures_=0;
    void retryBus(uint32_t now) {
        if(failures_<8)++failures_;
        if(failures_<8 || now-lastRecovery_<10000u)return;
        // ENV and INA are accessed serially from the application loop.
        // Reinitialize the shared bus without writing INA calibration.
        lastRecovery_=now;failures_=0;
        Wire.end();Wire.begin(8,9);Wire.setClock(100000);Wire.setTimeOut(25);
        Serial.println("[I2C RECOVERY] Bus restarted; heat waits for fresh measurements");
    }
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
