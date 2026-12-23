#include "BMSBinder.h"
#include "DualLogger.h"

namespace {
struct Beacon { char address[18]; };
QueueHandle_t reports=nullptr;
class ScanEvents : public NimBLEScanCallbacks {
    void onResult(const NimBLEAdvertisedDevice* device) override {
        auto address=device->getAddress().toString();
        if(address.size()!=17 || address.compare(0,8,"a4:c1:38")!=0)return;
        Beacon b{};
        memcpy(b.address,address.c_str(),17);
        xQueueSend(reports,&b,0);
    }
};
ScanEvents callbacks;
}

void BMSBinder::begin(){
    Preferences prefs;
    if(prefs.begin("bms_bind",true)){
        bound=prefs.getString("mac","");
        prefs.end();
    }
    NimBLEDevice::init("");
    if(!bound.isEmpty())return;
    reports=xQueueCreate(4,sizeof(Beacon));
    if(!reports)return;
    auto scan=NimBLEDevice::getScan();
    scan->setScanCallbacks(&callbacks);
    scan->setActiveScan(true);
    scan->setInterval(100);
    scan->setWindow(60);
    update();
}

void BMSBinder::update(){
    if(!bound.isEmpty() || !reports || !pending.isEmpty())return;
    auto scan=NimBLEDevice::getScan();
    Beacon b{};
    if(xQueueReceive(reports,&b,0)==pdTRUE){
        scan->stop();
        pending=b.address;
        Log.printf("[Main] Confirm matching BMS with BIND %s\n",pending.c_str());
        return;
    }
    if(!lastScan || millis()-lastScan>=30000){
        lastScan=millis();
        scan->start(10000);
    }
}

bool BMSBinder::confirm(const String& address){
    if(!bound.isEmpty() || pending.length()!=17 || pending!=address)return false;
    Preferences prefs;
    if(!prefs.begin("bms_bind",false))return false;
    bool ok=prefs.putString("mac",pending)==pending.length() && prefs.getString("mac","")==pending;
    prefs.end();
    if(ok){bound=pending;pending="";Log.println("[Main] BMS binding confirmed");}
    return ok;
}
