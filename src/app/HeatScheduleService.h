#pragma once
#include <Preferences.h>
#include <time.h>
#include "../core/HeatSchedule.h"
#include "../core/ManualHeatStop.h"

namespace Magadan {
class HeatScheduleService {
public:
    HeatSchedule calendar;
    const char* status="PAUSED";
    void begin(){
        Preferences p;
        if(!p.begin("mb-timers",true)){
            // New namespace is expected on first boot; save opens read/write.
            return;
        }
        HeatScheduleConfig saved;
        const bool valid=p.getBytesLength("config")==sizeof(saved)&&
            p.getBytes("config",&saved,sizeof(saved))==sizeof(saved)&&saved.valid();
        p.end();
        if(valid)calendar.config=saved;
    }
    bool save(const HeatScheduleConfig& next){
        if(!next.valid())return false;
        Preferences p;
        const bool opened=p.begin("mb-timers",false);
        const bool ok=opened&&p.putBytes("config",&next,sizeof(next))==sizeof(next);
        if(opened)p.end();
        if(!ok){pause("STORAGE_ERROR");return false;}
        calendar.config=next;return true;
    }
    bool arm(uint64_t phoneEpoch,uint32_t now){
        const uint64_t epoch=time(nullptr);
        if(!HeatSchedule::validClock(phoneEpoch)||!HeatSchedule::validClock(epoch)||
           (epoch>phoneEpoch?epoch-phoneEpoch:phoneEpoch-epoch)>60u){pause("CLOCK_ERROR");return false;}
        if(!calendar.arm(epoch,now)){pause("CLOCK_ERROR");return false;}
        status="ARMED";return true;
    }
    void pause(const char* reason="PAUSED"){calendar.pause();status=reason;}
    int dueSlot(SystemSnapshot& s,uint32_t now){
        if(!calendar.armed())return -1;
        if(s.otaInProgress||s.resetLock||!s.faultStorageReady){pause("PAUSED");return -1;}
        const uint64_t epoch=time(nullptr);
        const uint8_t mask=calendar.due(epoch,now);
        if(!calendar.armed()){status="CLOCK_ERROR";return -1;}
        if(!mask)return -1;
        // Consume even when busy/faulted; no queued, duplicated or prolonged starts.
        unsigned index=0;while(!(mask&(1u<<index)))++index;
        const auto next=calendar.consumed(mask,epoch);
        if(!save(next))return -1;
        if(s.manualHeat.active(now)||!s.driverReady){status="SKIPPED";return -1;}
        status="DUE";return int(index);
    }
};
}
