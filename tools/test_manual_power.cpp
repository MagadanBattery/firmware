#include "../src/core/HeaterControl.h"
#include <cassert>
#include <cstdio>
using namespace Magadan;
static void check(const HeaterControl& h,unsigned duty){
    for(auto d:h.duty)assert(d==duty);
}
int main(){
    SystemSnapshot s;
    auto& timer=s.manualHeat;
    assert(!timer.start(1000,9,100));assert(!timer.start(1000,61,100));
    assert(!timer.start(1000,10,101));assert(!timer.adjust(1000,20));
    assert(timer.start(1000,10,100));assert(timer.requestedDuty()==64);
    assert(timer.adjust(1000,50));assert(timer.requestedDuty()==32);
    assert(!timer.adjust(1000,101));assert(timer.requestedDuty()==32);
    assert(timer.adjust(1000,100));
    for(auto& c:s.temperatures.bms)c=6.0f;
    s.battery.chargeMosOn=true;
    HeatPermit p;p.manualMode=true;p.mode=HeatMode::Manual;p.allowed=true;p.reason=HeatBlock::None;p.controlMinimumC=6;
    HeaterControl h;
    uint32_t now=1000;
    for(;now<16000;now+=250){h.update(s,p,now);for(auto d:h.duty)assert(d<=64);}
    check(h,64);
    assert(timer.adjust(now,50));h.update(s,p,now);
    bool stillAboveTarget=false;for(auto d:h.duty){assert(d<=64);stillAboveTarget|=d>32;}
    assert(stillAboveTarget); // ordinary adjustment ramps; no direct jump for all three
    for(;now<24000;now+=250)h.update(s,p,now);
    check(h,32);
    assert(timer.adjust(now,0));for(;now<32000;now+=250)h.update(s,p,now);
    check(h,0);assert(timer.active(now));
    assert(timer.adjust(now,100));for(;now<46000;now+=250)h.update(s,p,now);
    check(h,64);
    s.temperatures.bms[0]=24.0f;h.update(s,p,now);for(auto d:h.duty)assert(d<=51); // immediate thermal reduction
    p.reason=HeatBlock::BmsTemperature;p.allowed=false;h.update(s,p,now);check(h,0);
    s.temperatures.bms[0]=6.0f;p.allowed=true;p.reason=HeatBlock::None;
    for(;now<60000;now+=250)h.update(s,p,now);
    check(h,64);
    p.graceRemainingMs=500;p.graceMaxC=6.0f;assert(timer.adjust(now,0));h.update(s,p,now);check(h,0); // no extra heat during grace
    timer.cancel();assert(!timer.adjust(now,100));
    assert(timer.start(now,60));assert(timer.powerPct==100); // unchanged console/default behavior
    puts("Manual power: range, unchanged ceiling, up/down ramp, zero, immediate thermal/fault/grace stop PASS");
}
