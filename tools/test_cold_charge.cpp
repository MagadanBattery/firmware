#include "../src/core/Telemetry.h"
#include <cassert>
#include <cstring>
using namespace Magadan;
static void check(const SystemSnapshot&s,const char* result){assert(!strcmp(coldChargeStatus(s,10000),result));}
int main(){
    SystemSnapshot s{};
    s.battery.frameFresh=true;s.battery.frameAgeMs=100;s.battery.mosValid=true;
    s.temperatures.bmsFresh=true;s.temperatures.bmsAgeMs=100;s.temperatures.absentMask=0;
    for(auto &t:s.temperatures.bms)t=10;
    s.battery.currentA=5;s.battery.chargeMosOn=true;
    check(s,"NO_COLD_CHARGE_DETECTED");
    s.temperatures.bms[0]=-10;check(s,"COLD_CHARGING");
    s.battery.currentA=0;check(s,"COLD_CHARGE_MOS_ON");
    s.battery.chargeMosOn=false;check(s,"COLD_MOS_OFF");
    s.battery.currentA=1;s.temperatures.absentMask=1;s.temperatures.bmsFresh=false;
    check(s,"CHARGING_TEMP_UNKNOWN");
    s.temperatures.bms[1]=0;check(s,"COLD_CHARGING");
    s.battery.frameFresh=false;s.environmentFresh=true;s.environmentTemp=-37;
    check(s,"COLD_CHARGE_UNKNOWN");
    s.environmentTemp=5;check(s,"UNKNOWN");
}
