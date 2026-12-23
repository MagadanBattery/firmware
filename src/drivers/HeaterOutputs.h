#pragma once
#include <Arduino.h>
#include <esp_timer.h>
#include "../core/SafetySupervisor.h"

namespace Magadan {
class HeaterOutputs {
public:
    void begin();
    void allOff();
    bool ready() const { return __atomic_load_n(&ready_, __ATOMIC_ACQUIRE); }
    bool apply(const HeatPermit& permit, const uint8_t (&duty)[3], uint32_t validMs);
    uint8_t applied(uint8_t z) const { return ready() && z < 3 ? __atomic_load_n(&applied_[z], __ATOMIC_RELAXED) : 0; }
private:
    bool ready_ = false;
    bool attached_[3] = {};
    uint8_t applied_[3] = {};
    SemaphoreHandle_t lock_ = nullptr;
    esp_timer_handle_t watchdog_ = nullptr;
    uint32_t last_ = 0, validMs_ = 0;
    bool writeDuty(uint8_t zone, uint8_t duty);
    void failOff();
    void expire(uint32_t now);
    static void checkDeadline(void* context);
};
}
