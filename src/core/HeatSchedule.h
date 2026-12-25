#pragma once
#include <stdint.h>
#include "Telemetry.h"

namespace Magadan {
// Calendar only: Magadan UTC+11, no dependence on the browser after arming.
// Timer requests still pass through ManualHeatTimer and SafetySupervisor.
struct HeatScheduleSlot {
    uint8_t enabled=0, hour=6, minute=30, days=0, duration=10, power=ManualHeatTimer::defaultPower;
    uint8_t reserved[2]={};
    uint32_t lastDay=0;
    bool valid() const {
        return enabled<=1 && hour<24 && minute<60 && days<128 &&
            duration>=ManualHeatTimer::minMinutes && duration<=ManualHeatTimer::maxMinutes &&
            power<=100 && (!enabled||power>0) && !reserved[0] && !reserved[1];
    }
};
struct HeatScheduleConfig {
    uint32_t version=1;
    HeatScheduleSlot slots[4];
    bool valid() const {
        if(version!=1)return false;
        for(const auto& slot:slots)if(!slot.valid())return false;
        return true;
    }
};
static_assert(sizeof(HeatScheduleSlot)==12,"schedule storage format");
static_assert(sizeof(HeatScheduleConfig)==52,"schedule storage format");

class HeatSchedule {
public:
    HeatScheduleConfig config;
    static constexpr uint32_t utcOffset=39600u;
    static bool validClock(uint64_t epoch){return epoch>=1735689600ULL&&epoch<4102444800ULL;}
    bool armed()const{return armed_;}
    void pause(){armed_=false;}
    // Require explicit arming after reboot, with a verified current clock.
    bool arm(uint64_t epoch,uint32_t now){
        if(!validClock(epoch)||!config.valid())return false;
        lastEpoch_=epoch;lastMs_=now;lastMinute_=epoch/60;armed_=true;return true;
    }
    // Return due bits once per calendar minute. Never catch up after a clock
    // jump, restart or prolonged stall. A backwards jump disarms the schedule.
    uint8_t due(uint64_t epoch,uint32_t now){
        if(!armed_)return 0;
        if(!validClock(epoch)||epoch<lastEpoch_){pause();return 0;}
        const uint64_t delta=epoch-lastEpoch_;
        const uint32_t elapsed=now-lastMs_;
        if(delta>uint64_t(elapsed/1000u)+2u||uint64_t(elapsed/1000u)>delta+2u){
            pause();return 0;
        }
        lastEpoch_=epoch;lastMs_=now;
        const uint64_t current=epoch/60;
        if(current==lastMinute_)return 0;
        const bool timely=current==lastMinute_+1 && epoch%60<=5;
        lastMinute_=current;
        if(!timely)return 0;
        const uint64_t local=epoch+utcOffset;
        const uint32_t day=uint32_t(local/86400u);
        const unsigned weekday=(day+3u)%7u; // Monday=0, 1970-01-01 Thursday.
        const unsigned minute=unsigned(local%86400u)/60u;
        uint8_t mask=0;
        for(unsigned i=0;i<4;i++){
            const auto& slot=config.slots[i];
            if(slot.enabled&&slot.valid()&&slot.lastDay<day&&
               minute==unsigned(slot.hour)*60u+slot.minute&&
               (!slot.days||(slot.days&(1u<<weekday))))mask|=uint8_t(1u<<i);
        }
        return mask;
    }
    // Consume every due slot before attempting to start. One-shot slots
    // disable themselves. Conflicts never extend an existing timer.
    HeatScheduleConfig consumed(uint8_t mask,uint64_t epoch)const{
        auto next=config;
        for(unsigned i=0;i<4;i++)if(mask&(1u<<i)){
            next.slots[i].lastDay=uint32_t((epoch+utcOffset)/86400u);
            if(!next.slots[i].days)next.slots[i].enabled=0;
        }
        return next;
    }
private:
    bool armed_=false;
    uint64_t lastEpoch_=0,lastMinute_=0;
    uint32_t lastMs_=0;
};
}
