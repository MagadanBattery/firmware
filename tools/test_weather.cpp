#include "../src/core/WeatherIntelligence.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace Magadan;
static void check(const WeatherIntelligence& w,const SystemSnapshot& s,uint32_t now,const char* want){
    assert(std::strcmp(w.risk(s,now),want)==0);
}
int main(){
    WeatherIntelligence w;
    SystemSnapshot s;
    s.battery.connected=s.battery.frameFresh=true;s.battery.frameAgeMs=10;
    s.battery.cellCount=4;s.battery.soc=99;
    s.temperatures.bmsFresh=true;s.temperatures.bmsAgeMs=10;s.temperatures.absentMask=0;
    s.externalSource=SourceState::Absent;
    for(float& c:s.temperatures.bms)c=6.2f;
    check(w,s,10,"WEATHER_MISSING");
    assert(!w.accept({NAN,-37,0,1},10));
    assert(!w.accept({-37,-38,7200,1},10));
    assert(!w.accept({-37,-38,0,0},10));
    assert(w.accept({-37,-38,60,1},10));
    check(w,s,10,"WATCH");
    s.temperatures.bms[1]=2.9f;
    check(w,s,10,"PREHEAT_ADVICE");
    s.battery.soc=60;check(w,s,10,"RESERVE");
    s.externalSource=SourceState::Present;check(w,s,10,"RESERVE");
    s.ina.fresh=true;s.ina.sampledMs=10;s.ina.volts[0]=s.ina.volts[1]=13.8f;
    s.battery.currentA=-1.0f;check(w,s,10,"RESERVE");
    s.battery.currentA=0.1f;check(w,s,10,"PREHEAT_ADVICE");
    assert(std::strcmp(w.risk(s,10,true),"RESERVE")==0);
    s.temperatures.bms[1]=-0.1f;check(w,s,10,"CELL_FROST");
    s.temperatures.bms[1]=-21.0f;check(w,s,10,"CELL_EXTREME_COLD");
    s.temperatures.bms[1]=NAN;check(w,s,10,"CELL_DATA_MISSING");
    s.temperatures.bms[1]=2;s.temperatures.bmsFresh=false;check(w,s,10,"CELL_DATA_MISSING");
    s.temperatures.bmsFresh=true;s.temperatures.absentMask=1;check(w,s,10,"CELL_DATA_MISSING");
    s.temperatures.absentMask=0;
    assert(!w.accept({-37,-38,1,1},2000)); // replay cannot reset age
    assert(w.tag(10)==1);
    check(w,s,7140010,"WEATHER_STALE");w.tick(7140010);assert(w.tag(7140010)==0);
    assert(w.accept({-37,-38,60,2},UINT32_MAX-1000));
    assert(w.fresh(500)); // millis wrap
    assert(w.ageSec(500)==61);
    assert(w.accept({5,2,0,3},600));check(w,s,600,"NORMAL");
    std::puts("Weather advisory: validity, missing sensors, reserve, forecast expiry and millis wrap PASS");
}
