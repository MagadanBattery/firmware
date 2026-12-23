#pragma once
#include <Arduino.h>
#include <atomic>
#include "HistoryFiles.h"

namespace Magadan {
class HistoryStorage {
public:
    void begin(HistoryData& live);
    void update(const HistoryData& live, uint32_t now);
    bool available() const { return task_ && healthy_.load(); }
private:
    HistoryFiles files_;
    TaskHandle_t task_ = nullptr;
    std::atomic<bool> busy_{false}, healthy_{false};
    uint32_t lastSave_ = 0, queuedRevision_ = 0;
    bool attempted_ = false;
    static void worker(void* context);
};
}
