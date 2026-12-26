#include "SafetySupervisor.h"
#include "SourceMonitor.h"
#include "HeaterControl.h"
#include "DashboardAnalytics.h"
#include "History.h"
#include <cassert>
#include <cstdio>
using namespace Magadan;

static SystemSnapshot input(uint32_t now=1000) {
    SystemSnapshot s;
    s.driverReady=true;
    s.ina.fresh=true;
    s.ina.sampledMs=now;
    s.ina.volts[0]=s.ina.volts[1]=14.16f;
    s.ina.volts[2]=3.312f;
    s.environmentFresh=s.environmentSht40=true;
    s.environmentTemp=-12;
    s.environmentSampleMs=now;
    s.battery.frameFresh=true;s.battery.frameAgeMs=100;
    s.battery.soc=90;s.battery.packVoltage=13.22f;
    s.battery.connected=true;s.battery.mosValid=true;s.battery.cellCount=4;
    s.battery.chargeMosOn=false;s.battery.currentA=0;
    s.temperatures.bmsFresh=true;
    s.temperatures.absentMask=0;s.temperatures.bmsAgeMs=100;
    for(float& t:s.temperatures.bms)t=-7;
    return s;
}
static void check(SystemSnapshot s,bool on,HeatBlock reason,uint32_t now=1000){
    SafetySupervisor safety;
    auto p=safety.evaluate(s,now);
    assert(p.allowed==on && p.reason==reason);
    assert(!p.reserve);
    HeaterControl heater;
    for(auto& d:heater.duty)d=255;
    heater.update(s,p,now);
    for(auto d:heater.duty)assert(d==(on?p.request.duty:0));
    assert((heatLeaseMs(s,p,now)>0)==on);
}
int main(){
    auto s=input();
    assert(s.manualHeat.start(1000,10,50));
    s.heatingEnabled=false;
    // Replay the actual generator temperature artifacts. A valid power
    // path with independently verified hardware thermostats is assumed.
    for(unsigned mask=0;mask<=15;++mask){
        for(int external=0;external<2;++external){
            auto m=s;
            m.ina.volts[0]=m.ina.volts[1]=external?14.16f:13.20f;
            m.battery.connected=false;m.battery.frameFresh=false;
            m.battery.soc=NAN;m.battery.mosValid=false;
            m.battery.baseProfileVerified=false;m.battery.cellLimitsApproved=false;
            m.temperatures.bmsFresh=false;m.temperatures.absentMask=uint8_t(mask);
            m.environmentFresh=false;m.environmentSht40=false;
            for(unsigned i=0;i<4;i++){m.temperatures.bms[i]=(mask&(1u<<i))?NAN:-39.0f;}
            check(m,true,HeatBlock::None);
            assert(evaluateHeatRequest(m,1000).duty==128);
        }
    }
    auto m=s;
    for(float& t:m.temperatures.bms)t=80;
    m.environmentTemp=40;m.battery.soc=0;
    check(m,true,HeatBlock::None);
    // Real thermal/electrical interruptions of the hardware path itself
    // cannot be simulated by this host test; the firmware cannot override them.
    m=s;m.ina.volts[0]=16;m.ina.volts[1]=16;check(m,true,HeatBlock::None);
    m.ina.volts[1]=16.001f;check(m,false,HeatBlock::PowerFault);
    m=s;m.ina.volts[0]=NAN;check(m,false,HeatBlock::PowerFault);
    m=s;m.ina.fresh=false;check(m,false,HeatBlock::PowerFault);
    m=s;m.ina.sampledMs=0;check(m,false,HeatBlock::PowerFault,1251);
    m=s;m.otaInProgress=true;check(m,false,HeatBlock::Ota);
    m=s;m.resetLock=true;check(m,false,HeatBlock::ResetLock);
    m=s;m.driverReady=false;check(m,false,HeatBlock::Driver);
    m=s;m.manualHeat.cancel();check(m,false,HeatBlock::Disabled);
    m=s;assert(m.manualHeat.adjust(1000,0));check(m,false,HeatBlock::None);
    SafetySupervisor sup;
    assert(heatLeaseMs(s,sup.evaluate(s,1000),1000)==10000);
    m=s;m.ina.sampledMs=600500;
    assert(heatLeaseMs(m,sup.evaluate(m,600500),600500)==500);
    m.ina.sampledMs=601000;check(m,false,HeatBlock::Disabled,601000);
    ManualHeatTimer wrap;assert(wrap.start(UINT32_MAX-100u,10,25));
    assert(wrap.remainingMs(0u)==599899u);wrap.cancel();assert(!wrap.active(0u));
    puts("MANUAL: actual 50% independent of BMS temp/SOC/BLE/source/SHT40; 16V, invalid INA, OTA, STOP, timer, watchdog PASS");

    s=input();
    // Exact 256-tick linear curve; endpoint 255 represents 256 hardware ticks.
    const struct {float t;unsigned ticks;} curve[]={{-55,256},{-50,256},{-30,177},{-20,138},{-10,98},{0,59},{10,20},{14,4},{15,0},{16,0}};
    for(const auto point:curve){
        s.environmentTemp=point.t;
        auto r=evaluateHeatRequest(s,1000);
        assert(pwmHardwareTicks(r.duty)==point.ticks);
        check(s,point.ticks!=0,HeatBlock::None);
    }
    s=input();s.humidityPct=NAN;s.ina.volts[2]=NAN;
    s.ina.volts[0]=s.ina.volts[1]=13.6f;
    s.battery.soc=20.01f;check(s,true,HeatBlock::None);
    assert(heatLeaseMs(s,sup.evaluate(s,1000),1000)==10000);
    s.ina.volts[0]=13.599f;check(s,false,HeatBlock::SourceAbsent);
    s.ina.volts[0]=13.6f;s.ina.volts[1]=13.599f;check(s,false,HeatBlock::SourceAbsent);
    s.ina.volts[1]=13.6f;s.battery.soc=20;check(s,false,HeatBlock::SocLimit);
    s.battery.soc=NAN;check(s,false,HeatBlock::SocUnknown);
    s.battery.soc=21;s.battery.frameFresh=false;check(s,false,HeatBlock::SocUnknown);
    s.battery.frameFresh=true;s.battery.frameAgeMs=2501;check(s,false,HeatBlock::SocUnknown);
    s.battery.frameAgeMs=100;s.environmentSht40=false;check(s,false,HeatBlock::EnvironmentStale);
    s.environmentSht40=true;s.environmentFresh=false;check(s,false,HeatBlock::EnvironmentStale);
    s.environmentFresh=true;s.environmentTemp=NAN;check(s,false,HeatBlock::EnvironmentStale);
    s.environmentTemp=14.9f;s.ina.sampledMs=6001;s.environmentSampleMs=1000;
    check(s,false,HeatBlock::EnvironmentStale,6001);
    s=input();s.ina.volts[0]=s.ina.volts[1]=16;check(s,true,HeatBlock::None);
    s.ina.volts[0]=16.01f;assert(evaluateHeatRequest(s,1000).enabled);check(s,false,HeatBlock::PowerFault);
    s=input();s.heatingEnabled=false;check(s,false,HeatBlock::Disabled);
    s=input();s.battery.currentA=-8;s.battery.soc=21;check(s,true,HeatBlock::None);
    // Corrupt BMS temperatures and suspicious offset change diagnostics, not AUTO.
    auto bad=s;bad.temperatures.bmsFresh=false;bad.temperatures.absentMask=0x0F;
    for(auto& t:bad.temperatures.bms)t=NAN;
    check(bad,true,HeatBlock::None);
    assert(temperatureCompensation(bad,1000).inhibitHeat);
    auto good=input();
    auto comp=temperatureCompensation(good,1000);
    assert(!comp.inhibitHeat&&fabsf(comp.guardC-8.2f)<0.001f);
    assert(displayTemperatures(good,1000).mode==DisplayTempMode::Offset);
    assert(sup.evaluate(good,1000).request.duty==sup.evaluate(bad,1000).request.duty);
    // Transition from running generator to parked, with no FROST autostart.
    HeaterControl h;
    auto p=sup.evaluate(good,1000);h.update(good,p,1000);assert(h.duty[0]>0);
    good.ina.volts[0]=good.ina.volts[1]=13.25f;good.ina.sampledMs=1250;
    p=sup.evaluate(good,1250);h.update(good,p,1250);
    assert(p.mode==HeatMode::WaitingSource&&!p.allowed);
    for(auto d:h.duty)assert(!d);
    p.mode=HeatMode::Frost;p.allowed=true;p.reason=HeatBlock::None;p.request.enabled=true;p.request.duty=255;
    h.update(good,p,1250);for(auto d:h.duty)assert(!d);
    puts("AUTO: linear -50..+15, SHT40 only, both INA >=13.6 and <=16, SOC>20, no FROST, diagnostics unchanged PASS");
}
