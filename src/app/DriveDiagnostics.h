#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <atomic>
#include "../core/SafetySupervisor.h"

namespace Magadan {
// Diagnostic-only snapshot recorder. Never supplies input to SafetySupervisor.
class DriveDiagnostics {
public:
    void begin(bool filesystemAvailable);
    void record(const SystemSnapshot&,const HeatPermit&,const uint8_t (&duty)[3],uint32_t now);
    void send(WebServer&);
private:
    enum Event : uint8_t { Boot=1, Before=2, Change=3, FaultSample=4, FrameErrors=5 };
    enum Flag : uint16_t {
        Ble=1, Connected=2, Frame=4, Temps=8, Ina=16, Profile=32, HeatEnabled=64,
        ChargeMos=128, DischargeMos=256, Permit=512, CompInhibit=1024, InputHigh=2048, AllValid=4096
    };
    struct Entry {
        uint32_t boot, ms, epoch, age, tempAge, crcErrors, invalidFrames;
        int16_t raw[4], cell10[4], mos10, inaMv[3], packMv, deltaMv;
        int32_t currentMa;
        uint16_t flags;
        uint8_t event, source, reason, absent, pwm[3], reset, stations, cells;
    };
    static constexpr unsigned capacity=96;
    struct Data {
        uint32_t magic=0x4d424431, revision=0;
        uint16_t head=0,count=0;
        Entry items[capacity]{};
        uint32_t crc=0;
    };
    Data live_{}, pending_{}, verify_{};
    Entry previous_{};
    uint32_t boot_=0,lastPoll_=0,lastPersist_=0,lastFault_=0,lastErrors_=0;
    uint32_t lastCounterCrc_=0,lastCounterInvalid_=0;
    bool started_=false,saveAttempted_=false,faultSampled_=false;
    int slot_=-1;
    TaskHandle_t task_=nullptr;
    std::atomic<bool> busy_{false},healthy_{false};
    std::atomic<uint32_t> completedRev_{0};
    static uint32_t checksum(const Data&);
    static bool valid(const Data&);
    static const char* path(int);
    bool read(int, Data&);
    void append(Entry,Event);
    void queue(uint32_t);
    static void worker(void*);
};
}
