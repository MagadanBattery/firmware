#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <atomic>
#include "../core/Telemetry.h"
#include "../drivers/HeaterOutputs.h"

namespace Magadan {
// Must be called immediately after PWM pins are initialised to OFF.
void smartOtaEarlyBoot();
class SmartOTA {
    enum Phase { Idle, Checking, Available, UpToDate, Installing, Restart, Error, Trial, Rollback };
    struct Manifest { uint32_t build=0,size=0;uint8_t hash[32]{};char notes[769]{}; };
    std::atomic<int> phase_{Idle}, progress_{0};
    std::atomic<const char*> error_{""};
    Manifest release_;
    uint32_t trialStart_=0, loops_=0;
    bool clockStarted_=false;
    SystemSnapshot* s_=nullptr; HeaterOutputs* outputs_=nullptr;
    static void worker(void*);
    bool fetchManifest(Manifest&);
    bool install();
    void fail(const char* reason){error_.store(reason);phase_.store(Error);}
    bool stopHeat();
public:
    void begin(SystemSnapshot&,HeaterOutputs&);
    void tick(bool dashboardReady);
    void connect(WebServer&);
    void action(WebServer&);
    void state(WebServer&);
};
}
