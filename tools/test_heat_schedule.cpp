#include <cassert>
#include <cstdio>
#include "../src/core/HeatSchedule.h"
using namespace Magadan;
int main(){
    // 2026-12-25 06:30 Magadan = 2026-12-24 19:30 UTC.
    constexpr uint64_t epoch=1798140600ULL; // boundary, local time verified below
    const uint64_t local=epoch+HeatSchedule::utcOffset;
    assert(local%60==0);
    uint32_t day=local/86400u;
    unsigned minute=(local%86400u)/60u;
    HeatSchedule h;
    assert(h.config.valid()&&!h.armed());
    auto& a=h.config.slots[0];
    a.enabled=1;a.hour=minute/60;a.minute=minute%60;a.duration=10;a.power=25;
    auto& b=h.config.slots[1];b=a;b.days=uint8_t(1u<<((day+3u)%7u));
    auto& c=h.config.slots[2];c=a;c.days=uint8_t(1u<<((day+4u)%7u));
    assert(h.due(epoch,0)==0);
    assert(!h.arm(1,0));
    assert(h.arm(epoch-2,1000));
    assert(h.due(epoch-1,2000)==0);
    const auto mask=h.due(epoch,3000);
    assert(mask==3);
    auto next=h.consumed(mask,epoch);
    assert(!next.slots[0].enabled&&next.slots[1].enabled);
    assert(next.slots[0].lastDay==day&&next.slots[1].lastDay==day);
    assert(next.slots[2].lastDay==0&&next.valid());
    h.config=next;
    assert(h.due(epoch,3100)==0);
    assert(h.due(epoch+1,4000)==0);
    // No repeat on same minute after an explicit arming or backwards clock jump.
    assert(h.arm(epoch-1,5000));
    assert(h.due(epoch,6000)==0);
    assert(h.due(epoch-1,7000)==0&&!h.armed());
    // An unconsumed slot is not run if the clock jumps forward or wake is late.
    h.config.slots[3]=a;h.config.slots[3].enabled=1;h.config.slots[3].lastDay=0;
    assert(h.arm(epoch-60,100));
    assert(h.due(epoch,200)==0&&!h.armed());
    assert(h.arm(epoch-5,1000));
    assert(h.due(epoch+20,26000)==0);
    // Millis wrap is safe.
    assert(h.arm(epoch-1,UINT32_MAX-499));
    assert(h.due(epoch,500)==8);
    h.pause();assert(!h.armed()&&h.due(epoch,500)==0);
    assert(h.arm(epoch,1000));assert(h.due(epoch+1,2000)==0);
    auto bad=h.config;bad.slots[1].hour=24;assert(!bad.valid());
    bad=h.config;bad.slots[1].power=0;assert(!bad.valid());
    ManualHeatTimer timer;assert(timer.start(500,10,25));assert(!timer.start(1000,60,100));
    puts("Schedule: 4 slots, weekday/one-shot, conflicts, no duplicate, clock jumps, no catch-up, wrap, bounds PASS");
}
