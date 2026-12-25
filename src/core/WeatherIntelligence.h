#pragma once
#include "Telemetry.h"

namespace Magadan {
// Advisory only. Forecasts are not measurements of cells and cannot grant heat
// or charge permission. A browser transfers a modelled outdoor temperature.
struct WeatherReport {
    float outdoorC=NAN, next6hMinC=NAN;
    uint32_t ageSec=0, tag=0;
};
class WeatherIntelligence {
public:
    static constexpr uint32_t maxAgeSec=7200;
    bool accept(const WeatherReport& r,uint32_t now) {
        if(!validWeather(r.outdoorC)||!validWeather(r.next6hMinC)||
           !r.tag||r.ageSec>=maxAgeSec)return false;
        // Repeated reports for the same forecast cannot make it younger.
        if(valid_&&r.tag==report_.tag&&r.ageSec<ageSec(now))return false;
        report_=r;received_=now;valid_=true;return true;
    }
    void tick(uint32_t now) {
        if(valid_&&ageSec(now)>=maxAgeSec)valid_=false;
    }
    uint32_t ageSec(uint32_t now) const {
        return report_.ageSec+(now-received_)/1000u;
    }
    uint32_t tag(uint32_t now) const {
        return fresh(now)?report_.tag:0;
    }
    bool fresh(uint32_t now) const {
        return valid_&&ageSec(now)<maxAgeSec;
    }
    const char* risk(const SystemSnapshot& s,uint32_t now,bool reserveLatched=false) const {
        if(!fresh(now))return report_.tag?"WEATHER_STALE":"WEATHER_MISSING";
        const auto& b=s.battery;const auto& t=s.temperatures;
        if(!b.connected||!b.frameFresh||b.frameAgeMs>2500||
           b.cellCount!=4||!t.bmsFresh||t.bmsAgeMs>2500||t.absentMask)
            return "CELL_DATA_MISSING";
        float low=100.0f;
        for(float c:t.bms) {
            if(!isfinite(c)||c<-40.0f||c>100.0f)return "CELL_DATA_MISSING";
            low=fminf(low,c);
        }
        // Actual readings take precedence; predicted air is never a substitute.
        if(low<-20.0f)return "CELL_EXTREME_COLD";
        if(low<=0.0f)return "CELL_FROST";
        const float outdoorLow=fminf(report_.outdoorC,report_.next6hMinC);
        if(outdoorLow>=0.0f)return "NORMAL";
        // The dashboard advice must not imply that remembered PRESENT alone
        // makes battery reserve irrelevant. Mirror only the power evidence,
        // never create or modify a safety permit.
        const bool externalNoDischarge=s.externalSource==SourceState::Present&&
            s.ina.fresh&&now-s.ina.sampledMs<=1250u&&
            isfinite(s.ina.volts[0])&&isfinite(s.ina.volts[1])&&
            s.ina.volts[0]>=13.6f&&s.ina.volts[0]<=14.8f&&
            s.ina.volts[1]>=13.6f&&s.ina.volts[1]<=14.8f&&
            isfinite(b.currentA)&&b.currentA>=0.0f;
        const bool reserve=reserveLatched||(!externalNoDischarge&&
            (!isfinite(b.soc)||b.soc<=60.0f||b.soc>100.0f));
        if(reserve&&low<=7.0f)return "RESERVE";
        // Uncalibrated advisory thresholds, not a closed-loop control.
        if(low<=3.0f&&outdoorLow<=-5.0f)return "PREHEAT_ADVICE";
        if(low<=7.0f||outdoorLow<=-20.0f)return "WATCH";
        return "NORMAL";
    }
private:
    static bool validWeather(float t){return isfinite(t)&&t>=-90.0f&&t<=65.0f;}
    WeatherReport report_;
    uint32_t received_=0;
    bool valid_=false;
};
}
