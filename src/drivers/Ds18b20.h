#pragma once
#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include "../core/Telemetry.h"

namespace Magadan {
class Ds18b20 {
public:
    void begin();
    void update(TemperatureSet& out, uint32_t nowMs);
private:
    OneWire oneWire_{4};
    DallasTemperature bus_{&oneWire_};
    DeviceAddress roms_[4]{};
    bool romValid_[4]{};
    uint8_t detected_ = 0;
    bool topologyValid_ = false;
    bool conversionPending_ = false;
    uint32_t conversionStartedMs_ = 0;
    uint32_t lastDiscoveryMs_ = 0;
    uint32_t lastSampleMs_ = 0;
    uint32_t sampleSequenceMs_ = 0;
    uint8_t failures_[4]{};
    void discover(uint32_t nowMs);
    static bool validTemperature(float value);
};
}
