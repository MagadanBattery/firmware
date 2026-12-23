#pragma once
#include "SafetySupervisor.h"

namespace Magadan {
// Advisory analytics only: no feedback into heating permissions or BMS settings.
enum class DisplayTempMode : uint8_t { Unknown=0, Baseline=1, Offset=2, RawCharging=3, RawNormal=4 };
struct DisplayTemperatures {
    float correction = NAN;
    float minimumRaw = NAN;
    float minimum = NAN;
    DisplayTempMode mode = DisplayTempMode::Unknown;
};
inline DisplayTemperatures displayTemperatures(const SystemSnapshot& s, uint32_t now) {
    DisplayTemperatures out;
    const auto& b = s.battery;
    const auto& t = s.temperatures;
    if (!b.connected || !b.frameFresh || b.frameAgeMs > 2500 ||
        !t.bmsFresh || t.bmsAgeMs > 2500 || b.cellCount != 4) return out;
    float lo = INFINITY;
    for (float v : t.bms) {
        if (!isfinite(v) || v <= -55 || v >= 125 || fabsf(v-85.0f)<0.001f) return out;
        lo = fminf(lo, v);
    }
    out.minimumRaw = lo;
    const auto comp = temperatureCompensation(s, now);
    if (!strcmp(comp.mode,"BASELINE")) out.mode = DisplayTempMode::Baseline;
    else if (!strcmp(comp.mode,"OFFSET_CANDIDATE")) out.mode = DisplayTempMode::Offset;
    else if (b.chargeMosOn) out.mode = DisplayTempMode::RawCharging;
    else {
        // Advisory display only. With fresh, agreeing INA channels, a normal
        // voltage difference is evidence against the observed offset. Do not
        // extrapolate the offset through the ambiguous 0.57..0.67 V band.
        const auto& ina=s.ina;
        const float d1=ina.volts[0]-b.packVoltage, d2=ina.volts[1]-b.packVoltage;
        if (!comp.inhibitHeat && b.mosValid && ina.fresh && now-ina.sampledMs<=1250 &&
            b.packVoltage>=10.0f && b.packVoltage<=14.6f &&
            ina.volts[0]>=11.0f && ina.volts[0]<=14.8f &&
            ina.volts[1]>=11.0f && ina.volts[1]<=14.8f &&
            fabsf(ina.volts[0]-ina.volts[1])<=0.10f &&
            d1>=-0.55f && d1<=0.57f && d2>=-0.55f && d2<=0.57f)
            out.mode=DisplayTempMode::RawNormal;
    }
    if (out.mode == DisplayTempMode::Unknown) return out;
    out.correction = out.mode == DisplayTempMode::Offset ? comp.correction : 0.0f;
    out.minimum = lo + out.correction;
    return out;
}
inline const char* displayModeName(DisplayTempMode mode) {
    switch (mode) {
        case DisplayTempMode::Baseline: return "BASELINE";
        case DisplayTempMode::Offset: return "OFFSET_CANDIDATE";
        case DisplayTempMode::RawCharging: return "RAW_CHARGING";
        case DisplayTempMode::RawNormal: return "RAW_NORMAL";
        default: return "UNVERIFIED";
    }
}
// Nameplate estimate, not measured current. Nominal 12 V is a configurable assumption.
inline float estimatedHeaterW(const SystemSnapshot& s, const uint8_t (&duty)[3], uint32_t now) {
    if (!(duty[0] || duty[1] || duty[2])) return 0.0f;
    if (!s.ina.fresh || now - s.ina.sampledMs > 1250 ||
        !isfinite(s.ina.volts[0]) || !isfinite(s.ina.volts[1]) ||
        fabsf(s.ina.volts[0]-s.ina.volts[1])>0.10f ||
        s.ina.volts[1]<11.0f || s.ina.volts[1]>14.8f) return NAN;
    constexpr float nominalV=12.0f;
    constexpr float nominalW[3]={13.0f,13.0f,60.0f};
    const float ratio=s.ina.volts[1]/nominalV;
    float watts=0;
    for (unsigned i=0;i<3;++i)
        watts+=nominalW[i]*ratio*ratio*(duty[i]==255 ? 1.0f : duty[i]/256.0f);
    return watts;
}
}
