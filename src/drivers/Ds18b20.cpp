#include "Ds18b20.h"
#include <math.h>
#include <string.h>

namespace Magadan {

static constexpr uint32_t DISCOVERY_RETRY_MS = 2000;
static constexpr uint32_t DISCOVERY_NORMAL_MS = 15000;

bool Ds18b20::validTemperature(float v) {
    return isfinite(v) && v > -55.0f && v < 125.0f &&
           fabsf(v - 85.0f) > 0.001f &&
           fabsf(v + 127.0f) > 0.001f;
}

void Ds18b20::begin() {
    bus_.setWaitForConversion(false);
    discover(millis());
}

void Ds18b20::discover(uint32_t now) {
    bus_.begin();

    lastDiscoveryMs_ = now;

    detected_ = 0;
    topologyValid_ = true;

    // Always use the fixed, previously verified ROM mapping.
    // Discovery order on the OneWire bus is irrelevant.
    for (uint8_t i = 0; i < 4; i++) {
        memcpy(roms_[i], expectedProbeRoms[i], 8);

        romValid_[i] = bus_.isConnected(expectedProbeRoms[i]);

        if (romValid_[i]) {
            ++detected_;
        } else {
            topologyValid_ = false;
        }
    }

    Serial.printf(
        "[DS18B20] GPIO4 detected=%u topology=%s retry=%lu ms\n",
        detected_,
        topologyValid_ ? "4_ROM_OK" : "PARTIAL",
        static_cast<unsigned long>(
            topologyValid_ ? DISCOVERY_NORMAL_MS : DISCOVERY_RETRY_MS
        )
    );

    for (uint8_t i = 0; i < 4; i++) {
        Serial.printf(
            "[DS18B20] #%u ROM=%s status=%s\n",
            i + 1,
            romValid_[i] ? "FIXED" : "WAITING",
            romValid_[i] ? "OK" : "NOT_FOUND"
        );
    }

    conversionPending_ = false;
}

void Ds18b20::update(TemperatureSet& out, uint32_t now) {

    out.probesAgeMs =
        out.probesFresh ? now - sampleSequenceMs_ : UINT32_MAX;

    if (out.probesAgeMs > 2500) {
        out.probesFresh = false;
    }

    // Fast automatic recovery after electrical interference.
    const uint32_t retryInterval =
        topologyValid_ ? DISCOVERY_NORMAL_MS : DISCOVERY_RETRY_MS;

    if (!conversionPending_ &&
        now - lastDiscoveryMs_ >= retryInterval) {

        discover(now);

        out.detectedProbeCount = detected_;
        out.probeRomsVerified = topologyValid_;

        for (uint8_t i = 0; i < 4; i++) {
            out.probeRomValid[i] = romValid_[i];
            memcpy(out.probeRoms[i], roms_[i], 8);
        }

        if (!topologyValid_) {
            out.probesFresh = false;
            out.probesAgeMs = UINT32_MAX;

            for (float& t : out.probes) {
                t = NAN;
            }

            return;
        }
    }

    // Start a new conversion.
    if (!conversionPending_ &&
        now - lastSampleMs_ >= 1000) {

        lastSampleMs_ = now;

        if (!oneWire_.reset()) {
            topologyValid_ = false;
            out.probesFresh = false;
            out.probesAgeMs = UINT32_MAX;

            for (float& t : out.probes) {
                t = NAN;
            }

            Serial.println(
                "[DS18B20] BUS RESET FAILED; recovery scheduled"
            );

            return;
        }

        conversionStartedMs_ =
            bus_.requestTemperatures().timestamp;

        conversionPending_ = true;
        return;
    }

    if (!conversionPending_ ||
        now - conversionStartedMs_ < 800) {
        return;
    }

    bool allValid = true;

    for (uint8_t i = 0; i < 4; i++) {

        ++out.probeSequence[i];

        float temperature = NAN;

        if (romValid_[i]) {
            temperature = bus_.getTempC(roms_[i]);
        }

        if (!validTemperature(temperature)) {

            allValid = false;
            topologyValid_ = false;

            if (failures_[i] < 255) {
                ++failures_[i];
            }

            out.probes[i] = NAN;

            Serial.printf(
                "[DS18B20] #%u READ FAILED count=%u\n",
                i + 1,
                failures_[i]
            );

        } else {

            failures_[i] = 0;
            out.probes[i] = temperature;
        }
    }

    out.detectedProbeCount = detected_;
    out.probeRomsVerified = topologyValid_;

    for (uint8_t i = 0; i < 4; i++) {
        out.probeRomValid[i] = romValid_[i];
        memcpy(out.probeRoms[i], roms_[i], 8);
    }

    out.probesFresh = allValid;
    conversionPending_ = false;

    sampleSequenceMs_ = conversionStartedMs_;

    out.probesAgeMs =
        allValid ? now - sampleSequenceMs_ : UINT32_MAX;

    if (out.probesAgeMs > 2500) {
        out.probesFresh = false;
    }

    Serial.printf(
        "[DS18B20] sample=%s",
        allValid ? "VALID" : "INVALID"
    );

    for (float t : out.probes) {
        Serial.printf(" %.2f", t);
    }

    Serial.println();
}

}