#include "DriveDiagnostics.h"
#include "../core/SourceMonitor.h"
#include "DualLogger.h"
#include <LittleFS.h>
#include <WiFi.h>
#include <esp_system.h>
#include <time.h>
#include <stddef.h>

namespace Magadan {
namespace {
int16_t scaled(float value,float factor) {
    if(!isfinite(value)||value*factor<-32767.0f||value*factor>32767.0f)return INT16_MIN;
    return int16_t(lroundf(value*factor));
}
int32_t milli(float v) {
    return isfinite(v)&&fabsf(v)<=1000000.0f?int32_t(lroundf(v*1000.0f)):INT32_MIN;
}
}
uint32_t DriveDiagnostics::checksum(const Data& d) {
    const auto* p=reinterpret_cast<const uint8_t*>(&d);
    uint32_t c=0xffffffff;
    for(size_t n=0;n<offsetof(Data,crc);++n) {
        c^=p[n];for(unsigned j=0;j<8;++j)c=(c>>1)^((c&1)?0xedb88320u:0);
    }
    return ~c;
}
bool DriveDiagnostics::valid(const Data& d) {
    return d.magic==0x4d424431 && d.head<capacity && d.count<=capacity && d.crc==checksum(d);
}
const char* DriveDiagnostics::path(int slot) {return slot?"/mb-drive-b.bin":"/mb-drive-a.bin";}
bool DriveDiagnostics::read(int slot,Data& d) {
    auto f=LittleFS.open(path(slot),"r");
    return f&&f.size()==sizeof(d)&&f.read(reinterpret_cast<uint8_t*>(&d),sizeof(d))==sizeof(d)&&valid(d);
}
void DriveDiagnostics::begin(bool fs) {
    boot_=esp_random();
    if(!fs)return;
    const bool exists=LittleFS.exists(path(0))||LittleFS.exists(path(1));
    for(int i=0;i<2;++i) {
        if(read(i,verify_)&&(slot_<0||int32_t(verify_.revision-live_.revision)>0)) {
            live_=verify_;slot_=i;
        }
    }
    if(exists&&slot_<0) {Log.println("[DRIVE] Archive invalid; RAM only, old files preserved");return;}
    completedRev_.store(live_.revision);
    if(xTaskCreate(worker,"drive-log",4096,this,1,&task_)!=pdPASS){task_=nullptr;return;}
    healthy_.store(true);
}
void DriveDiagnostics::append(Entry e,Event event) {
    e.event=event;
    live_.items[live_.head]=e;
    live_.head=(live_.head+1)%capacity;
    if(live_.count<capacity)++live_.count;
    ++live_.revision;
    if(event==Change||event==Boot||event==FrameErrors) {
        Log.printf("[DRIVE] event=%u boot=%08lx ms=%lu flags=%04X mask=%02X reason=%u source=%u crc=%lu invalid=%lu pwm=%u,%u,%u\n",
            unsigned(event),(unsigned long)e.boot,(unsigned long)e.ms,unsigned(e.flags),unsigned(e.absent),unsigned(e.reason),unsigned(e.source),
            (unsigned long)e.crcErrors,(unsigned long)e.invalidFrames,unsigned(e.pwm[0]),unsigned(e.pwm[1]),unsigned(e.pwm[2]));
    }
}
void DriveDiagnostics::record(const SystemSnapshot& s,const HeatPermit& p,const uint8_t (&duty)[3],uint32_t now) {
    // Snapshot fast state transitions even between periodic 250 ms samples.
    // No flash operations on the control-loop thread.
    const auto& b=s.battery;const auto& t=s.temperatures;
    const bool fastChange=(bool(previous_.flags&Ble)!=b.bleConnected)||
        (bool(previous_.flags&Connected)!=b.connected)||(bool(previous_.flags&Frame)!=b.frameFresh)||
        (bool(previous_.flags&Temps)!=t.bmsFresh)||previous_.absent!=t.absentMask||
        previous_.reason!=uint8_t(p.reason)||previous_.source!=uint8_t(s.externalSource);
    if(started_&&!fastChange&&now-lastPoll_<250){queue(now);return;}lastPoll_=now;
    const auto comp=temperatureCompensation(s,now);
    bool allValid=t.bmsFresh;
    for(float v:t.bms)allValid=allValid&&isfinite(v)&&v>=-40&&v<125&&fabsf(v-85.0f)>0.001f;
    Entry e{};
    e.boot=boot_;e.ms=now;
    const time_t stamp=time(nullptr);if(stamp>=1735689600&&uint64_t(stamp)<=UINT32_MAX)e.epoch=uint32_t(stamp);
    e.age=b.frameAgeMs;e.tempAge=t.bmsAgeMs;e.crcErrors=b.checksumErrors;e.invalidFrames=b.invalidFrames;
    const uint8_t order[]={3,1,0,2};
    for(unsigned i=0;i<4;++i){e.raw[i]=t.bmsRaw[order[i]];e.cell10[i]=scaled(t.bms[order[i]],10);}
    e.mos10=scaled(b.mosC,10);
    for(unsigned i=0;i<3;++i){e.inaMv[i]=scaled(s.ina.volts[i],1000);e.pwm[i]=duty[i];}
    e.packMv=scaled(b.packVoltage,1000);e.currentMa=milli(b.currentA);e.deltaMv=scaled(comp.delta,1000);
    e.flags=(b.bleConnected?Ble:0)|(b.connected?Connected:0)|(b.frameFresh?Frame:0)|(t.bmsFresh?Temps:0)|
        (s.ina.fresh?Ina:0)|(b.profileVerified?Profile:0)|(s.heatingEnabled?HeatEnabled:0)|
        (b.chargeMosOn?ChargeMos:0)|(b.dischargeMosOn?DischargeMos:0)|(p.allowed?Permit:0)|
        (comp.inhibitHeat?CompInhibit:0)|(s.ina.fresh&&s.ina.volts[0]>=13.8f&&s.ina.volts[1]>=13.8f?InputHigh:0)|(allValid?AllValid:0);
    e.source=uint8_t(s.externalSource);e.reason=uint8_t(p.reason);e.absent=t.absentMask;e.cells=b.cellCount;
    e.reset=uint8_t(esp_reset_reason());e.stations=WiFi.softAPgetStationNum();
    if(!started_){started_=true;append(e,Boot);lastFault_=now;}
    else {
        const bool changed=e.flags!=previous_.flags||e.source!=previous_.source||e.reason!=previous_.reason||e.absent!=previous_.absent||e.cells!=previous_.cells||e.stations!=previous_.stations;
        if(changed){append(previous_,Before);append(e,Change);lastFault_=now;faultSampled_=false;}
        else if((e.crcErrors!=lastCounterCrc_||e.invalidFrames!=lastCounterInvalid_)&&now-lastErrors_>=30000){append(e,FrameErrors);lastErrors_=now;lastCounterCrc_=e.crcErrors;lastCounterInvalid_=e.invalidFrames;}
        else if((!(e.flags&AllValid)||!(e.flags&Frame)||!(e.flags&Ina))&&now-lastFault_>=(faultSampled_?120000u:15000u)){append(e,FaultSample);lastFault_=now;faultSampled_=true;}
    }
    previous_=e;queue(now);
}
void DriveDiagnostics::queue(uint32_t now) {
    if(!task_||busy_.load())return;
    if(healthy_.load()&&completedRev_.load()==live_.revision)return;
    if(saveAttempted_&&now-lastPersist_<(healthy_.load()?10000u:30000u))return;
    saveAttempted_=true;lastPersist_=now;pending_=live_;busy_.store(true);xTaskNotifyGive(task_);
}
void DriveDiagnostics::worker(void* ptr) {
    auto& d=*static_cast<DriveDiagnostics*>(ptr);
    for(;;) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        if(!d.busy_.load())continue;
        const int next=d.slot_==0?1:0;
        d.pending_.crc=checksum(d.pending_);
        auto f=LittleFS.open(path(next),"w");
        bool ok=false;
        if(f) {const size_t n=f.write(reinterpret_cast<const uint8_t*>(&d.pending_),sizeof(d.pending_));f.close();
            ok=n==sizeof(d.pending_)&&d.read(next,d.verify_)&&d.verify_.crc==d.pending_.crc;
        }
        if(ok){d.slot_=next;d.completedRev_.store(d.pending_.revision);}
        if(d.healthy_.exchange(ok)!=ok)Log.println(ok?"[DRIVE] Storage recovered":"[DRIVE] Storage write failed; RAM only");
        d.busy_.store(false);
    }
}
void DriveDiagnostics::send(WebServer& server) {
    server.sendHeader("Cache-Control","no-store");
    String head=String("MAGADAN DRIVE DIAGNOSTICS v1\nstorage=")+(healthy_.load()?"FLASH":"RAM")+
        " count="+String(live_.count)+"\nraw/cell/MOS in 0.1C; INA/pack/delta in mV; current in mA; PWM 0..255; -32768/-2147483648=unavailable; age 4294967295=unavailable; raw data may be stale/invalid. absent mask uses BMS wire order.\n"
        "flags(hex): 1 BLE,2 connected,4 frameFresh,8 tempsFresh,10 INA,20 profile,40 enabled,80 chargeMOS,100 dischargeMOS,200 permit,400 compensationInhibit,800 inputHigh,1000 validTemps. epoch=0 means clock unavailable.\n";
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);server.send(200,"text/plain; charset=utf-8","");server.sendContent(head);
    char line[480];
    for(unsigned i=0;i<live_.count;++i) {
        const auto& e=live_.items[(live_.head+capacity-live_.count+i)%capacity];
        const char* names[]={"?","BOOT","BEFORE","CHANGE","FAULT_SAMPLE","FRAME_ERRORS"};
        snprintf(line,sizeof(line),"%s boot=%08lx ms=%lu epoch=%lu reset=%u wifiClients=%u flags=%04X source=%s reason=%s age=%lu tempAge=%lu absent=%02X cells=%u CRC=%lu invalid=%lu RAW=%d,%d,%d,%d TEMP=%d,%d,%d,%d MOS=%d INA=%d,%d,%d V=%d I=%ld delta=%d PWM=%u,%u,%u\n",
            e.event<=5?names[e.event]:"?",(unsigned long)e.boot,(unsigned long)e.ms,(unsigned long)e.epoch,unsigned(e.reset),unsigned(e.stations),unsigned(e.flags),
            sourceName(static_cast<SourceState>(e.source)),heatBlockName(static_cast<HeatBlock>(e.reason)),(unsigned long)e.age,(unsigned long)e.tempAge,unsigned(e.absent),unsigned(e.cells),
            (unsigned long)e.crcErrors,(unsigned long)e.invalidFrames,e.raw[0],e.raw[1],e.raw[2],e.raw[3],e.cell10[0],e.cell10[1],e.cell10[2],e.cell10[3],e.mos10,e.inaMv[0],e.inaMv[1],e.inaMv[2],e.packMv,(long)e.currentMa,e.deltaMv,unsigned(e.pwm[0]),unsigned(e.pwm[1]),unsigned(e.pwm[2]));
        server.sendContent(line);
    }
    server.sendContent("");
}
}
