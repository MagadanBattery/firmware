#include "../src/core/HeaterControl.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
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
    assert(timer.start(1000,10,100));
    HeatPermit p;p.manualMode=true;p.mode=HeatMode::Manual;p.allowed=true;p.reason=HeatBlock::None;
    HeaterControl h;
    uint32_t now=1000;
    auto update=[&](){p.request=evaluateHeatRequest(s,now);h.update(s,p,now);};
    for(unsigned pct:{0u,25u,50u,75u,100u,37u,0u}){
        assert(timer.adjust(now,pct));update();check(h,pwmDutyForPercent(pct));
        now+=250;
    }
    assert(timer.adjust(now,100));update();check(h,255);
    p.allowed=false;p.reason=HeatBlock::PowerFault;update();check(h,0);
    p.allowed=true;p.reason=HeatBlock::None;update();check(h,255);
    p.mode=HeatMode::Frost;update();check(h,0);
    p.mode=HeatMode::Manual;timer.cancel();update();check(h,0);
    assert(timer.start(now,60));assert(timer.powerPct==25 && timer.requestedDuty()==64);
    puts("Manual power: exact 0..100%, immediate stop, no BMS temperature power ceiling, excluded FROST PASS");
}
