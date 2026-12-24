#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "../core/Telemetry.h"

namespace Magadan {
class EnvironmentSensor {
public:
    void begin();
    void update(SystemSnapshot& snapshot,uint32_t nowMs);
private:
    enum class Kind:uint8_t { None,Sht40,Aht20 };
    Kind kind_=Kind::None;
    uint8_t address_=0;
    uint32_t lastReadMs_=0;
    uint32_t lastGoodMs_=0;
    uint8_t failures_=0;
    void probe();
    static uint8_t crc8(const uint8_t* data,uint8_t length);
    bool read(float& temperature,float& humidity);
};
}
