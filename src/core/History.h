#pragma once
#include "SafetySupervisor.h"
#include "SourceMonitor.h"
#include "DashboardAnalytics.h"
#include <stddef.h>
#include <string.h>

namespace Magadan {
// Stable column order for live telemetry, the local chart and history export.
inline void temperatures(const SystemSnapshot& s, float* out) {
    const auto& t = s.temperatures;
    constexpr uint8_t order[] = {3, 1, 0, 2};
    // Display and history preserve individually valid, fresh sensor readings.
    // SafetySupervisor still requires the complete four-sensor set.
    for (unsigned i = 0; i < 4; ++i) {
        const auto j=order[i]; const float v=t.bms[j];
        out[i]=s.battery.frameFresh && t.bmsAgeMs<=2500 && !(t.absentMask&(1u<<j)) &&
            isfinite(v) && v>=-40.0f && v<=120.0f && fabsf(v-85.0f)>0.001f ? v : NAN;
    }
    for (unsigned i = 0; i < 3; ++i) out[i+4] =
        t.probesFresh && t.matchesRom(probeForZone[i]) ? t.probes[probeForZone[i]] : NAN;
    out[7] = t.probesFresh && t.matchesRom(electronicsProbe) ? t.probes[electronicsProbe] : NAN;
    out[8] = s.battery.frameFresh ? s.battery.mosC : NAN;
    out[9] = s.environmentFresh ? s.environmentTemp : NAN;
}

inline bool electronicsOk(const TemperatureSet& t) {
    return t.probesFresh && t.probesAgeMs <= 2500 && t.matchesRom(electronicsProbe)
        && isfinite(t.probes[electronicsProbe]);
}

// Only measurements and events are persisted. No pointers or heater permissions.
struct HistoryData {
    static constexpr unsigned series = 10, samples = 120, events = 40;
    static constexpr uint32_t version = 0x4d420602;
    static constexpr uint32_t legacyVersion = 0x4d420601;
    // Indexed by the same ring slot as points. No inference for migrated samples.
    struct Meta {
        int16_t correction10 = INT16_MIN;
        uint16_t heatW10 = UINT16_MAX; // average estimated heater power over preceding interval
        uint8_t mode = 0;
        uint8_t continuous = 0;
    };
    struct Sample { uint32_t at, boot, id; int16_t values[series]; };
    struct Event { uint32_t at, boot, id; char text[31]; uint8_t zone; };
    uint32_t format = version, revision = 0, boot = 0;
    uint16_t head = 0, count = 0, next = 0, used = 0;
    Sample points[samples]{};
    Event log[events]{};
    Meta metadata[samples]{};
    uint32_t crc = 0;

    const Sample& oldestFirst(unsigned i) const { return points[(head+samples-count+i)%samples]; }
    const Event& newestFirst(unsigned i) const { return log[(next+events-1-i)%events]; }

    const Meta& metaOldestFirst(unsigned i) const { return metadata[(head+samples-count+i)%samples]; }
    uint32_t checksumPrefix(size_t length) const {
        uint32_t c = 0xffffffffu;
        const auto* bytes = reinterpret_cast<const uint8_t*>(this);
        for (size_t i = 0; i < length; ++i) {
            c ^= bytes[i];
            for (int bit = 0; bit < 8; ++bit) c = (c >> 1) ^ ((c & 1) ? 0xedb88320u : 0u);
        }
        return ~c;
    }
    uint32_t checksum() const { return checksumPrefix(offsetof(HistoryData, crc)); }
    bool valid() const {
        if (format != version || head >= samples || count > samples || next >= events ||
            used > events || checksum() != crc) return false;
        for (unsigned i=0; i<used; ++i) {
            const auto& entry = newestFirst(i);
            if (entry.zone > 3 || entry.text[sizeof(entry.text)-1]) return false;
            for (const char* c=entry.text; *c; ++c)
                if (!(*c >= 'A' && *c <= 'Z') && *c != '_' && !(*c >= '0' && *c <= '9')) return false;
        }
        return true;
    }
};
static_assert(offsetof(HistoryData, metadata) == 5620, "Legacy prefix changed");
static_assert(sizeof(HistoryData::Meta) == 6, "Unexpected metadata layout");
static_assert(sizeof(HistoryData) == 6344, "Change history format version when layout changes");


struct WarmForecast {
    float rate=NAN, minutes=NAN;
    unsigned windows=0;
    const char* status="LEARNING";
};
inline float historyRawMinimum(const HistoryData::Sample& s) {
    int16_t lo=INT16_MAX;
    for(unsigned i=0;i<4;++i) {
        if(s.values[i]==INT16_MIN)return NAN;
        if(s.values[i]<lo)lo=s.values[i];
    }
    return lo/10.0f;
}
inline bool comparableWindow(const HistoryData& d, unsigned end, unsigned mode,
                             float currentRaw, float currentAir, float currentW, float& rate) {
    constexpr unsigned steps=10; // nominal five minutes; 11 points
    if(end<steps)return false;
    const unsigned start=end-steps;
    const auto& a=d.oldestFirst(start);
    float xx=0,xy=0,x=0,y=0,watts=0;
    float first=historyRawMinimum(a);
    if(!isfinite(first))return false;
    for(unsigned i=start;i<=end;++i) {
        const auto& point=d.oldestFirst(i);
        const auto& m=d.metaOldestFirst(i);
        const float v=historyRawMinimum(point);
        if(point.boot!=a.boot || m.mode!=mode || !isfinite(v) ||
            fabsf(v-currentRaw)>5 || point.values[9]==INT16_MIN ||
            fabsf(point.values[9]/10.0f-currentAir)>5)return false;
        if(i>start) {
            const uint32_t gap=point.at-d.oldestFirst(i-1).at;
            if(gap<29000 || gap>45000 || !m.continuous || m.heatW10==UINT16_MAX)return false;
            watts+=m.heatW10/10.0f;
            if(fabsf(v-historyRawMinimum(d.oldestFirst(i-1)))>1.0f)return false;
        }
        const float min=(point.at-a.at)/60000.0f;
        x+=min;y+=v;xx+=min*min;xy+=min*v;
    }
    watts/=steps;
    if(fabsf(watts-currentW)>fmaxf(2.0f,currentW*0.35f))return false;
    constexpr float n=steps+1;
    const float den=n*xx-x*x;
    if(den<=0)return false;
    rate=(n*xy-x*y)/den;
    return isfinite(rate);
}
inline WarmForecast forecastCharge(const HistoryData& d,const SystemSnapshot& s,
                                    const HeatPermit& p,const DisplayTemperatures& t,
                                    float watts,uint32_t now) {
    WarmForecast out;
    constexpr float target=10.0f; // verified DEV6 recovery profile reported in logs
    if(!s.battery.frameFresh){out.status="UNAVAILABLE";return out;}
    if(s.battery.chargeMosOn){out.status=s.battery.currentA>0.2f?"CHARGING":"CHARGE_ALLOWED";return out;}
    if(!s.battery.profileVerified || !isfinite(t.minimumRaw) ||
        t.mode==DisplayTempMode::Unknown || !s.environmentFresh ||
        !isfinite(s.environmentTemp)){out.status="UNAVAILABLE";return out;}
    if(t.minimumRaw>=target){out.status="WAIT_BMS";return out;}
    if(!p.allowed || p.onBattery || s.externalSource!=SourceState::Present ||
        !isfinite(watts) || watts<=0){out.status="PAUSED";return out;}
    if(d.count<11)return out;
    const auto& latest=d.oldestFirst(d.count-1);
    if(latest.boot!=d.boot || now-latest.at>45000 ||
        !isfinite(historyRawMinimum(latest)) ||
        fabsf(historyRawMinimum(latest)-t.minimumRaw)>0.5f)return out;
    float recent=0;
    const unsigned mode=static_cast<unsigned>(t.mode);
    if(!comparableWindow(d,d.count-1,mode,t.minimumRaw,s.environmentTemp,watts,recent))return out;
    if(recent<=0.01f){out.status="NO_RISE";return out;}
    float total=0;unsigned count=0;
    // Non-overlapping older windows, including restored sessions if comparable.
    for(int end=int(d.count)-11;end>=10;end-=10) {
        float old;
        if(comparableWindow(d,unsigned(end),mode,t.minimumRaw,s.environmentTemp,watts,old)) {
            total+=old;++count;
        }
    }
    out.windows=1+count;
    out.rate=count ? 0.7f*recent+0.3f*(total/count) : recent;
    if(out.rate<=0.01f){out.status="NO_RISE";return out;}
    out.minutes=(target-t.minimumRaw)/out.rate;
    if(out.minutes>1440.0f){out.minutes=NAN;out.status="TOO_LONG";return out;}
    out.status="ESTIMATE";
    return out;
}

class History {
public:
    HistoryData data;
    void record(const SystemSnapshot& s, const HeatPermit& p, uint8_t activeMask,
                const uint8_t (&duty)[3], uint32_t now) {
        const auto display=displayTemperatures(s,now);
        const float watts=estimatedHeaterW(s,duty,now);
        const bool eligible=p.allowed && !p.onBattery && s.externalSource==SourceState::Present &&
            s.battery.profileVerified && !s.battery.chargeMosOn && activeMask &&
            isfinite(display.minimum) && isfinite(watts) && watts>0 &&
            s.environmentFresh && isfinite(s.environmentTemp);
        const uint32_t dt=now-lastTrack_;
        // Exclude gaps, mode changes, pauses and outages from forecast training.
        if (sampled_) {
            if (!eligible || !lastEligible_ || dt>1000 ||
                display.mode!=intervalMode_) intervalContinuous_=false;
            if (intervalContinuous_) { wattMs_ += lastWatts_*dt; trackedMs_ += dt; }
        }
        lastTrack_=now; lastWatts_=watts; lastEligible_=eligible;
        const bool first = !started_;
        if (first) {
            started_ = true;
            ++data.boot;
            event(now, "BOOT");
        }
        if (ble_ != s.battery.bleConnected) event(now, s.battery.bleConnected ? "BLE_ON" : "BLE_OFF");
        if (fresh_ != s.battery.frameFresh) event(now, s.battery.frameFresh ? "DATA_ON" : "DATA_OFF");
        if (enabled_ != s.heatingEnabled) event(now, s.heatingEnabled ? "ARM" : "DISARM");
        if (source_ != s.externalSource) event(now, sourceName(s.externalSource));
        if (first || previous_.reason != p.reason) event(now, heatBlockName(p.reason));
        if (!previous_.onBattery && p.onBattery) event(now, "RESERVE");
        if (previous_.preheatDemand != p.preheatDemand) event(now, p.preheatDemand ? "COLD" : "WARM");

        // DS18B20 is retired in BMS-only mode; retain old events in the archive.
        for (unsigned i=0; i<3; ++i) {
            if (previous_.zone[i] != p.zone[i])
                event(now, p.zone[i] == HeatBlock::None ? "ZONE_RESTORED" : heatBlockName(p.zone[i]), i+1);
            const uint8_t bit = 1u << i;
            if ((activeMask ^ running_) & bit) event(now, (activeMask & bit) ? "START" : "STOP", i+1);
        }
        running_ = activeMask;
        source_ = s.externalSource;
        enabled_ = s.heatingEnabled;
        ble_ = s.battery.bleConnected;
        fresh_ = s.battery.frameFresh;
        previous_ = p;

        if (sampled_ && now - lastMs_ < 30000) return;
        float values[HistoryData::series];
        temperatures(s, values);
        bool hasData = false;
        for (float v : values) hasData |= isfinite(v);
        if (!sampled_ && !hasData) return;
        sampled_ = true;
        lastMs_ = now;
        auto& point = data.points[data.head];
        point.at = now;
        point.boot = data.boot;
        point.id = ++data.revision;
        for (unsigned i=0; i<HistoryData::series; ++i)
            point.values[i] = isfinite(values[i]) ? int16_t(roundf(values[i]*10)) : INT16_MIN;
        auto& meta=data.metadata[data.head];
        meta={};
        meta.correction10=isfinite(display.correction) ? int16_t(roundf(display.correction*10)) : INT16_MIN;
        meta.mode=static_cast<uint8_t>(display.mode);
        if (intervalContinuous_ && eligible && trackedMs_>=29000 && trackedMs_<=45000) {
            meta.heatW10=uint16_t(roundf(wattMs_/trackedMs_*10));
            meta.continuous=1;
        }
        intervalMode_=display.mode; intervalContinuous_=eligible;
        trackedMs_=0; wattMs_=0;
        data.head = (data.head+1) % HistoryData::samples;
        if (data.count < HistoryData::samples) ++data.count;
    }
private:
    uint32_t lastMs_ = 0;
    HeatPermit previous_;
    SourceState source_ = SourceState::Unknown;
    uint8_t running_ = 0;
    bool started_ = false, sampled_ = false, enabled_ = false, ble_ = false, fresh_ = false;
    uint32_t lastTrack_=0, trackedMs_=0;
    float lastWatts_=0, wattMs_=0;
    bool lastEligible_=false, intervalContinuous_=false;
    DisplayTempMode intervalMode_=DisplayTempMode::Unknown;
    void event(uint32_t now, const char* text, uint8_t zone = 0) {
        auto& entry = data.log[data.next];
        entry = {now, data.boot, ++data.revision, {}, zone};
        for (unsigned j=0; text[j] && j+1<sizeof(entry.text); ++j) entry.text[j] = text[j];
        data.next = (data.next+1) % HistoryData::events;
        if (data.used < HistoryData::events) ++data.used;
    }
};
}
