#include "SafetySupervisor.h"
#include "HeaterControl.h"
#include "DashboardAnalytics.h"
#include "History.h"
#include <cassert>
#include <cstdio>
using namespace Magadan;

static SystemSnapshot cold() {
    SystemSnapshot s;
    s.driverReady=true;
    s.externalSource=SourceState::Present;
    auto& b=s.battery;
    b.bleConnected=b.connected=b.frameFresh=b.mosValid=b.baseProfileVerified=b.cellLimitsApproved=b.profileVerified=b.dischargeMosOn=true;
    b.frameAgeMs=100; b.cellCount=4;
    b.mosC=-7.7f; b.mosTripC=80; b.mosRecoveryC=70;
    b.packVoltage=13.199f; b.currentA=0;
    s.temperatures.bmsFresh=true; s.temperatures.bmsAgeMs=100; s.temperatures.absentMask=0;
    s.temperatures.bms[0]=-11.9f; s.temperatures.bms[1]=-12.0f;
    s.temperatures.bms[2]=-12.2f; s.temperatures.bms[3]=-11.9f;
    s.ina.fresh=true; s.ina.volts[0]=14.680f; s.ina.volts[1]=14.552f; s.ina.volts[2]=3.312f;
    return s;
}
static HeatPermit step(SafetySupervisor& safety, SystemSnapshot& s, uint32_t now) {
    s.ina.sampledMs=now;
    return safety.evaluate(s,now);
}
static void blocked(SystemSnapshot s, HeatBlock reason) {
    SafetySupervisor safety;
    auto p=step(safety,s,1000);
    assert(!p.allowed && p.reason==reason);
    HeaterControl heat;
    heat.duty[0]=heat.duty[1]=heat.duty[2]=40;
    heat.update(s,p,1000);
    assert(!heat.duty[0]&&!heat.duty[1]&&!heat.duty[2]);
}
int main() {
    auto s=cold();
    SafetySupervisor safety;
    HeaterControl heat;
    const float samples[][2]={{14.600f,14.536f},{14.456f,14.488f},{14.680f,14.552f}};
    bool allowed=false;
    for(uint32_t now=1000;now<=16000;now+=250) {
        const auto& v=samples[(now/250)%3];
        s.ina.volts[0]=v[0];s.ina.volts[1]=v[1];
        const auto p=step(safety,s,now);
        const auto comp=temperatureCompensation(s,now);
        assert(!comp.inhibitHeat && fabsf(comp.guardC-8.2f)<0.001f);
        assert(displayTemperatures(s,now).mode==DisplayTempMode::Offset);
        if(now<2000)assert(!p.allowed && p.reason==HeatBlock::RecoveryConfirm);
        else {assert(p.allowed && p.reason==HeatBlock::None);allowed=true;}
        heat.update(s,p,now);
    }
    assert(allowed && heat.duty[0] && heat.duty[1] && heat.duty[2]);
    printf("Replay actual screenshots: heater permission continuous, PWM=%u,%u,%u\n",heat.duty[0],heat.duty[1],heat.duty[2]);
    // Larger discrepancy, both channels beyond observed offset envelope, pack
    // voltage outside calibration, and meaningful current must still inhibit.
    auto bad=cold();bad.ina.volts[0]=14.720f;blocked(bad,HeatBlock::TempOffsetUnverified);
    bad=cold();bad.ina.volts[0]=14.720f;bad.ina.volts[1]=14.592f;blocked(bad,HeatBlock::TempOffsetUnverified);
    bad=cold();bad.battery.packVoltage=13.31f;blocked(bad,HeatBlock::TempOffsetUnverified);
    bad=cold();bad.battery.currentA=0.25f;blocked(bad,HeatBlock::TempOffsetUnverified);
    bad=cold();bad.ina.volts[0]=14.82f;blocked(bad,HeatBlock::TempOffsetUnverified);
    bad=cold();bad.ina.volts[0]=14.81f;bad.ina.volts[1]=14.81f;blocked(bad,HeatBlock::TempOffsetUnverified);
    bad=cold();bad.temperatures.bmsFresh=false;bad.temperatures.bms[2]=NAN;bad.temperatures.absentMask=4;blocked(bad,HeatBlock::BmsTemperature);
    float t[HistoryData::series];temperatures(bad,t);
    assert(isfinite(t[0])&&isfinite(t[1])&&isfinite(t[2])&&!isfinite(t[3]));
    bad.battery.frameFresh=false;temperatures(bad,t);for(int i=0;i<4;i++)assert(!isfinite(t[i]));
    bad=cold();bad.battery.frameAgeMs=2501;blocked(bad,HeatBlock::BmsStale);
    bad=cold();bad.ina.fresh=false;blocked(bad,HeatBlock::TempOffsetUnverified);
    bad=cold();bad.temperatures.bms[0]=40;blocked(bad,HeatBlock::OverTemperature);
    bad=cold();bad.temperatures.bms[0]=32;blocked(bad,HeatBlock::OverTemperature);
    bad=cold();bad.ina.volts[0]=14.6f;bad.ina.volts[1]=14.55f;bad.heatingEnabled=false;blocked(bad,HeatBlock::Disabled);
    bad=cold();bad.ina.volts[0]=14.6f;bad.ina.volts[1]=14.55f;bad.externalSource=SourceState::Absent;blocked(bad,HeatBlock::SourceAbsent);
    bad=cold();bad.battery.dischargeMosOn=false;blocked(bad,HeatBlock::DischargeMosOff);
    bad=cold();bad.battery.cellLimitsApproved=false;blocked(bad,HeatBlock::CellLimits);
    bad=cold();bad.battery.chargeMosOn=true;bad.ina.volts[2]=2.9f;blocked(bad,HeatBlock::PowerFault);
    // A real fault stops an already running heater; no debounce of faults.
    s=cold();s.ina.volts[0]=14.82f;
    const auto p=step(safety,s,16250);assert(!p.allowed);
    heat.update(s,p,16250);for(auto duty:heat.duty)assert(duty==0);
    puts("Safety regression: missing/stale temp, INA/offset, high temp, profile, source, MOS, manual STOP, instant PWM OFF PASS");
}
