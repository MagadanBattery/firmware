#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <atomic>
#include <esp_ota_ops.h>
#include <psa/crypto.h>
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
    uint32_t session_=0, received_=0, lastChunk_=0, started_=0;
    esp_ota_handle_t handle_=0;
    const esp_partition_t* next_=nullptr;
    psa_hash_operation_t sha_=PSA_HASH_OPERATION_INIT;
    bool writerOpen_=false;
    uint8_t chunk_[8192]{};
    void abortTransfer(const char* reason);
    bool parseManifest(const String&,Manifest&);
    SystemSnapshot* s_=nullptr; HeaterOutputs* outputs_=nullptr;
    void fail(const char* reason){error_.store(reason);phase_.store(Error);}
    bool stopHeat();
public:
    void begin(SystemSnapshot&,HeaterOutputs&);
    void tick(bool dashboardReady);
    void manifest(WebServer&);
    void chunk(WebServer&);
    void finish(WebServer&);
    void action(WebServer&);
    void state(WebServer&);
};
}
