#include "../src/core/HeaterControl.h"
#include <cassert>
#include <cstdio>
using namespace Magadan;
static void check(const HeaterControl& h,unsigned duty){
    for(auto d:h.duty)assert(d==duty);
}
int main(){
    static_assert(pwmDutyForPercent(0)==0 && pwmDutyForPercent(25)==64 &&
                  pwmDutyForPercent(50)==128 && pwmDutyForPercent(75)==192 &&
                  pwmDutyForPercent(100)==255);
    static_assert(pwmHardwareTicks(255)==256 && pwmHardwareTicks(254)==254 &&
                  pwmHardwareTicks(128)==128 && pwmHardwareTicks(0)==0);
    SystemSnapshot s;
    auto& timer=s.manualHeat;
    assert(!timer.start(1000,9,100));assert(!timer.start(1000,61,100));
    assert(!timer.start(1000,10,101));assert(!timer.adjust(1000,20));
    assert(timer.start(1000,10,100));assert(timer.requestedDuty()==255);
    assert(timer.adjust(1000,50));assert(timer.requestedDuty()==128);
    assert(!timer.adjust(1000,101));assert(timer.requestedDuty()==128);
    assert(timer.adjust(1000,100));
    for(auto& c:s.temperatures.bms)c=6.0f;
    s.battery.chargeMosOn=true;
    HeatPermit p;p.manualMode=true;p.mode=HeatMode::Manual;p.allowed=true;p.reason=HeatBlock::None;p.controlMinimumC=6;
    p.onBattery=true; // full manual request also works on battery when permitted
    HeaterControl h;
    uint32_t now=1000;
    auto update=[&](){p.request=evaluateHeatRequest(s,now);h.update(s,p,now);};
    update();assert(h.duty[0]==8&&h.duty[1]==0&&h.duty[2]==0);
    auto advance=[&](uint32_t ms){const auto end=now+ms;for(;now<end;now+=250)update();};
    advance(60000);check(h,255);
    assert(timer.adjust(now,50));update();
    bool stillAboveTarget=false;for(auto d:h.duty)stillAboveTarget|=d>128;
    assert(stillAboveTarget);
    advance(25000);check(h,128);
    assert(timer.adjust(now,0));advance(25000);check(h,0);assert(timer.active(now));
    assert(timer.adjust(now,100));advance(60000);check(h,255);
    s.temperatures.bms[0]=24.0f;update();for(auto d:h.duty)assert(d<=51);
    p.reason=HeatBlock::BmsTemperature;p.allowed=false;update();check(h,0);
    s.temperatures.bms[0]=6.0f;p.allowed=true;p.reason=HeatBlock::None;
    advance(60000);check(h,255);
    // Measurement grace remains limited to the old low-power ceiling, with no increase.
    p.graceRemainingMs=500;p.graceMaxC=6.0f;update();check(h,64);
    assert(timer.adjust(now,0));update();check(h,0);
    assert(timer.adjust(now,100));update();check(h,0);
    p.graceRemainingMs=0;advance(60000);check(h,255);
    // Retired FROST mode cannot actuate, even with an erroneous allowed permit.
    p.manualMode=false;p.mode=HeatMode::Frost;p.controlMinimumC=-10;update();check(h,0);
    timer.cancel();assert(!timer.adjust(now,100));
    assert(timer.start(now,60));assert(timer.powerPct==25 && timer.requestedDuty()==64);
    puts("Manual power: absolute 0/25/50/75/100, full 256 hardware ticks, battery ramp, thermal/fault/grace cutbacks, retired FROST denial and legacy defaults PASS");
}
