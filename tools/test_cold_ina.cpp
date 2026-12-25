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
    // Replay the three real states plus wider independent bus readings.
    const float samples[][2]={{14.600f,14.536f},{14.456f,14.488f},{14.680f,14.552f},
                              {14.720f,14.552f},{14.720f,14.592f},{14.680f,14.000f},{14.000f,14.680f}};
    bool allowed=false;
    for(uint32_t now=1000;now<=16000;now+=250) {
        const auto& v=samples[(now/250)%(sizeof(samples)/sizeof(samples[0]))];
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
    printf("Replay actual screenshots and wider INA readings: permission continuous, PWM=%u,%u,%u\n",heat.duty[0],heat.duty[1],heat.duty[2]);
    // A wide difference is no longer an interlock. Independent out-of-range,
    // stale and invalid readings, implausible calibration circumstances and
    // real thermal faults still block. Mixed offset indications use the
    // existing conservative guard, never a fabricated fixed correction.
    auto mixed=cold();mixed.ina.volts[0]=14.68f;mixed.ina.volts[1]=13.70f;
    mixed.ina.sampledMs=16500;
    auto c=temperatureCompensation(mixed,16500);
    assert(!c.inhibitHeat && fabsf(c.guardC-8.2f)<0.001f && !isfinite(c.correction));
    assert(displayTemperatures(mixed,16500).mode==DisplayTempMode::Unknown);
    const auto mp=step(safety,mixed,16500);assert(mp.allowed);
    mixed.temperatures.bms[0]=32.0f;blocked(mixed,HeatBlock::OverTemperature);
    auto normal=cold();normal.ina.volts[0]=13.1f;normal.ina.volts[1]=13.6f;
    normal.ina.sampledMs=1000;
    assert(displayTemperatures(normal,1000).mode==DisplayTempMode::Baseline);
    auto wide=cold();wide.ina.volts[0]=14.68f;wide.ina.volts[1]=14.0f;
    wide.ina.sampledMs=1000;uint8_t duty[3]={72,72,72};
    assert(isfinite(estimatedHeaterW(wide,duty,1000)));
    auto bad=cold();bad.ina.volts[0]=10.9f;blocked(bad,HeatBlock::TempOffsetUnverified);
    bad=cold();bad.ina.volts[1]=NAN;blocked(bad,HeatBlock::TempOffsetUnverified);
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
    bad=cold();bad.ina.volts[0]=14.6f;bad.ina.volts[1]=14.55f;bad.externalSource=SourceState::Absent;blocked(bad,HeatBlock::SocUnknown);
    bad=cold();bad.battery.dischargeMosOn=false;blocked(bad,HeatBlock::DischargeMosOff);
    bad=cold();bad.battery.cellLimitsApproved=false;blocked(bad,HeatBlock::CellLimits);
    bad=cold();bad.battery.chargeMosOn=true;bad.ina.volts[2]=2.9f;blocked(bad,HeatBlock::PowerFault);
    // A real fault stops an already running heater; no debounce of faults.
    s=cold();s.ina.volts[0]=14.82f;
    const auto p=step(safety,s,16750);assert(!p.allowed);
    heat.update(s,p,16750);for(auto duty:heat.duty)assert(duty==0);
    puts("Safety regression: missing/stale temp, INA/offset, high temp, profile, source, MOS, manual STOP, instant PWM OFF PASS");

    // DEV7: cold start at -37 C, no data is not evidence that heating is safe.
    auto winter=cold();
    winter.environmentFresh=true; winter.environmentTemp=-37;
    winter.battery.chargeMosOn=true;
    for(float& v:winter.temperatures.bms)v=-37;
    SafetySupervisor recovery;
    HeaterControl winterHeat;
    winter.battery.frameFresh=false;winter.temperatures.bmsFresh=false;
    winter.ina.fresh=false;
    assert(coldRecovery(winter,1000));
    assert(!step(recovery,winter,1000).allowed);
    winter.environmentFresh=false;
    assert(!coldRecovery(winter,1000)); // all data missing: cause unknown
    winter.boardTempFresh=true;winter.boardTempC=-35;winter.boardTempSampleMs=1000;
    assert(coldRecovery(winter,1000)); // independent cold silicon measurement
    assert(!step(recovery,winter,1000).allowed); // diagnosis is never heat permission
    assert(!coldRecovery(winter,6001)); // stale internal temperature is not evidence
    winter.boardTempFresh=false;
    winter.environmentFresh=true;
    winter.battery.frameFresh=winter.temperatures.bmsFresh=winter.ina.fresh=true;
    for(uint32_t now=1250;now<2250;now+=250)assert(!step(recovery,winter,now).allowed);
    assert(step(recovery,winter,2250).allowed);
    // Expired PWM lease requalifies: no old duty and no sticky fault.
    recovery.requireRecovery();
    assert(step(recovery,winter,2500).reason==HeatBlock::RecoveryConfirm);
    for(uint32_t now=2750;now<3500;now+=250)assert(!step(recovery,winter,now).allowed);
    assert(step(recovery,winter,3500).allowed);
    // Unexpected loop gap cannot count as healthy confirmation.
    assert(step(recovery,winter,5000).reason==HeatBlock::RecoveryConfirm);
    for(uint32_t now=5250;now<6000;now+=250)assert(!step(recovery,winter,now).allowed);
    assert(step(recovery,winter,6000).allowed);
    winter.otaInProgress=true;
    assert(step(recovery,winter,6250).reason==HeatBlock::Ota);
    winter.otaInProgress=false;
    assert(step(recovery,winter,6500).reason==HeatBlock::RecoveryConfirm);
    for(uint32_t now=6750;now<7500;now+=250)assert(!step(recovery,winter,now).allowed);
    assert(step(recovery,winter,7500).allowed);
    winter.heatingEnabled=false;
    assert(step(recovery,winter,7750).reason==HeatBlock::Disabled);
    assert(step(recovery,winter,8000).reason==HeatBlock::Disabled);
    winter.heatingEnabled=true;
    assert(step(recovery,winter,8250).reason==HeatBlock::RecoveryConfirm);
    for(uint32_t now=8500;now<9250;now+=250)assert(!step(recovery,winter,now).allowed);
    assert(step(recovery,winter,9250).allowed);
    // Genuine raw overtemperature stops immediately and persists after 3s.
    winter.temperatures.bms[0]=42;
    for(uint32_t now=9500;now<=12500;now+=250)
        assert(step(recovery,winter,now).reason==HeatBlock::OverTemperature);
    assert(recovery.criticalLatched());
    winter.temperatures.bms[0]=-37;
    assert(step(recovery,winter,12750).reason==HeatBlock::FaultLatched);
    puts("DEV7 cold recovery (-37 C), no blind heat, PWM lease, OTA hold, manual STOP, real overtemp latch PASS");

    // DEV9 timed manual mode on battery, independent from charging status.
    auto m=cold();
    m.battery.chargeMosOn=true;m.battery.currentA=-3.0f;m.battery.soc=90;
    m.battery.cellVoltageLimitsValid=true;m.battery.cellMinV=3.25f;
    m.battery.cellMaxV=3.35f;m.battery.cellUvpV=2.8f;m.battery.cellOvpV=3.65f;
    m.externalSource=SourceState::Absent;m.heatingEnabled=false;
    for(float& v:m.temperatures.bms)v=8.0f;
    assert(!m.manualHeat.start(1000,9));assert(!m.manualHeat.start(1000,61));
    assert(m.manualHeat.start(1000,10));assert(!m.manualHeat.start(1250,60));
    assert(m.manualHeat.remainingMs(1000)==600000u);
    SafetySupervisor manual;HeaterControl manualControl;
    for(uint32_t now=1000;now<=16000;now+=250){
        auto mp=step(manual,m,now);
        assert(mp.manualMode);
        if(now>=2000)assert(mp.allowed && mp.onBattery);
        manualControl.update(m,mp,now);
        for(auto duty:manualControl.duty)assert(duty<=ManualHeatTimer::maxDuty);
    }
    assert(manualControl.duty[0]&&manualControl.duty[1]&&manualControl.duty[2]);
    m.battery.soc=60;
    auto reserve=step(manual,m,16250);assert(!reserve.allowed && reserve.reason==HeatBlock::SocLimit);
    manualControl.update(m,reserve,16250);for(auto duty:manualControl.duty)assert(duty==0);
    // External voltage and no discharge do not consume battery reserve.
    auto charging=m;charging.externalSource=SourceState::Present;charging.battery.currentA=1.0f;
    SafetySupervisor ext;
    for(uint32_t now=1000;now<=2000;now+=250){
        auto ep=step(ext,charging,now);
        if(now==2000)assert(ep.allowed && !ep.onBattery);
    }
    m.battery.soc=90;
    auto expired=step(manual,m,601000);assert(!expired.manualMode&&!expired.allowed);
    ManualHeatTimer wrap;assert(wrap.start(UINT32_MAX-100u,60));
    assert(wrap.remainingMs(0u)==3599899u);wrap.cancel();assert(!wrap.active(0u));
    m.manualHeat.cancel();assert(m.manualHeat.start(1000,10));
    auto unsafe=m;unsafe.battery.cellMinV=2.99f;blocked(unsafe,HeatBlock::ManualLowVoltage);
    unsafe=m;for(float& v:unsafe.temperatures.bms)v=-37;blocked(unsafe,HeatBlock::ColdDischarge);
    unsafe=m;unsafe.temperatures.bms[0]=25;blocked(unsafe,HeatBlock::ManualTemperature);
    unsafe=m;unsafe.temperatures.bmsFresh=false;unsafe.temperatures.bms[0]=NAN;
    unsafe.temperatures.absentMask=1;blocked(unsafe,HeatBlock::BmsTemperature);
    // DEV11: replay reported 6.2..6.9 C and 99% SOC with actual live cell
    // voltage proof. MANUAL is independent of charge MOS and source state.
    auto logged=m;logged.battery.chargeMosOn=false;logged.battery.currentA=0;
    logged.battery.soc=99;logged.battery.packVoltage=13.238f;
    logged.ina.volts[0]=12.784f;logged.ina.volts[1]=12.784f;logged.ina.volts[2]=3.320f;
    logged.temperatures.bms[0]=6.9f;logged.temperatures.bms[1]=6.3f;
    logged.temperatures.bms[2]=6.2f;logged.temperatures.bms[3]=6.5f;
    SafetySupervisor logManual;HeaterControl logHeat;
    for(uint32_t now=1000;now<=2500;now+=250){
        auto lp=step(logManual,logged,now);logHeat.update(logged,lp,now);
        if(now==2000)assert(lp.allowed&&logHeat.duty[0]>0); // first qualified step
    }
    const auto timerLeft=logged.manualHeat.remainingMs(2500);
    logged.battery.cellMinV=NAN;
    assert(step(logManual,logged,2750).reason==HeatBlock::CellVoltageUnknown);
    assert(timerLeft>0&&logged.manualHeat.active(2750));
    logged.battery.cellMinV=3.30f;
    for(uint32_t now=3000;now<=4000;now+=250){
        auto lp=step(logManual,logged,now);
        if(now==4000)assert(lp.allowed);
    }
    // Battery frost: +6 C no heat; below 0 starts; 60% ends and
    // a rounding fluctuation must not resume until external charging returns.
    auto a=logged;a.manualHeat.cancel();a.heatingEnabled=true;
    a.externalSource=SourceState::Absent;
    SafetySupervisor frost;HeaterControl frostHeat;
    for(uint32_t now=1000;now<=2500;now+=250)assert(!step(frost,a,now).allowed);
    for(float& v:a.temperatures.bms)v=-1;
    for(uint32_t now=2750;now<=6500;now+=250){
        auto fp=step(frost,a,now);frostHeat.update(a,fp,now);
        if(now>=6000)assert(fp.allowed&&fp.mode==HeatMode::Frost&&fp.onBattery);
        for(auto duty:frostHeat.duty)assert(duty<=ManualHeatTimer::maxDuty);
    }
    a.battery.soc=60;
    auto fp=step(frost,a,6750);assert(!fp.allowed&&fp.reason==HeatBlock::SocLimit);
    frostHeat.update(a,fp,6750);for(auto duty:frostHeat.duty)assert(!duty);
    a.battery.soc=61;assert(step(frost,a,7000).reason==HeatBlock::SocLimit);
    a.externalSource=SourceState::Present;a.battery.currentA=0;
    a.ina.volts[0]=13.92f;a.ina.volts[1]=13.90f;
    for(uint32_t now=7250;now<=8250;now+=250){
        auto ep=step(frost,a,now);
        if(now==8250)assert(ep.allowed&&ep.mode==HeatMode::ChargePreheat&&!ep.onBattery);
    }
    // Charge preheat at the reported +6 C when the charge MOS is OFF:
    // INA compensation's estimated +8.2 C is a cutback, not a substitute
    // for the BMS's physical charge-enable temperature.
    auto cpre=logged;cpre.manualHeat.cancel();cpre.heatingEnabled=true;
    cpre.externalSource=SourceState::Present;cpre.battery.soc=60;
    cpre.ina.volts[0]=13.92f;cpre.ina.volts[1]=13.90f;
    SafetySupervisor cps;HeaterControl cph;
    for(uint32_t now=1000;now<=6000;now+=250){
        auto cp=step(cps,cpre,now);cph.update(cpre,cp,now);
        if(now>=2000)assert(cp.allowed&&cp.mode==HeatMode::ChargePreheat&&!cp.onBattery);
        for(auto duty:cph.duty)assert(duty<=ManualHeatTimer::maxDuty);
    }
    assert(cph.duty[0]&&cph.duty[1]&&cph.duty[2]);
    for(float& v:cpre.temperatures.bms)v=10;
    auto cp=step(cps,cpre,6250);assert(!cp.allowed);
    cph.update(cpre,cp,6250);for(auto duty:cph.duty)assert(!duty);
    // Loss of source at +6 C must not inherit previous charge demand.
    for(float& v:cpre.temperatures.bms)v=6;
    cpre.externalSource=SourceState::Absent;cpre.ina.volts[0]=12.784f;cpre.ina.volts[1]=12.784f;
    for(uint32_t now=6500;now<=10000;now+=250)assert(!step(cps,cpre,now).allowed);
    // Below LF105 discharge limit, no battery-powered heat, even with high SOC.
    cpre.battery.soc=99;
    for(float& v:cpre.temperatures.bms)v=-37;
    blocked(cpre,HeatBlock::ColdDischarge);
    // External voltage alone does not permit battery discharge below the
    // reserve. A live negative BMS current must enforce the same floor.
    auto net=logged;net.manualHeat.cancel();net.heatingEnabled=true;
    net.externalSource=SourceState::Present;net.battery.chargeMosOn=true;
    net.battery.currentA=-1;net.battery.soc=60;
    blocked(net,HeatBlock::SocLimit);
    net.battery.currentA=0;net.ina.volts[0]=12.8f;net.ina.volts[1]=12.8f;
    blocked(net,HeatBlock::SocLimit);
    // No measurements, even with frost evidence or a manual request, never
    // give a new heater permit.
    auto blind=logged;blind.battery.frameFresh=false;blind.temperatures.bmsFresh=false;
    blind.environmentFresh=true;blind.environmentTemp=-37;
    blocked(blind,HeatBlock::BmsStale);
    puts("DEV11: actual 6 C manual, two AUTO modes, 60% latch, true BMS preheat target and charge-mos-off PASS");
    // A single explicitly missing sensor permits a bounded hold of existing
    // low power, never an increase. Three missing sensors do not.
    a=m;a.heatingEnabled=false;a.boardTempFresh=true;a.boardTempC=-10;
    SafetySupervisor grace;HeaterControl held;
    for(uint32_t now=1000;now<=6000;now+=250){
        a.boardTempSampleMs=now;
        auto gp=step(grace,a,now);held.update(a,gp,now);
    }
    assert(held.duty[0]&&held.duty[1]&&held.duty[2]);
    a.temperatures.bmsFresh=false;a.temperatures.bms[0]=NAN;
    a.temperatures.bmsRaw[0]=-2000;a.temperatures.absentMask=1;
    const auto previousDuty=held.duty[0];
    auto gp=step(grace,a,6250);assert(gp.allowed&&gp.graceRemainingMs>0);
    held.update(a,gp,6250);assert(held.duty[0]<=previousDuty);
    gp=step(grace,a,7500);assert(!gp.allowed && gp.reason==HeatBlock::BmsTemperature);
    held.update(a,gp,7500);for(auto duty:held.duty)assert(!duty);
    puts("DEV9: manual timer 10..60, battery reserve, cold-discharge protection, AUTO 0/+10, single-sensor grace and timeout PASS");
}
