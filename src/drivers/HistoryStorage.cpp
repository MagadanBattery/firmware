#include "DualLogger.h"
#include "HistoryStorage.h"
#include <LittleFS.h>
#include <esp_partition.h>

namespace Magadan {
namespace {
bool mountHistory() {
    if (LittleFS.begin(false)) return true;
    // A previous filesystem may contain user data. Initialise only a completely
    // erased DEV6 partition. Any read error or unexpected layout leaves it alone.
    const auto* part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                                ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
    if (!part || part->address != 0xc90000 || part->size != 0x360000 || part->encrypted) return false;
    uint8_t block[1024];
    for (size_t offset=0; offset<part->size; offset+=sizeof(block)) {
        if (esp_partition_read_raw(part, offset, block, sizeof(block)) != ESP_OK) return false;
        for (auto byte : block) if (byte != 0xff) return false;
        if ((offset & 0x1ffff) == 0) delay(1);
    }
    return LittleFS.format() && LittleFS.begin(false);
}
}

void HistoryStorage::begin(HistoryData& live) {
    if (!mountHistory() || !files_.restore(LittleFS, live)) {
        Log.println("[HISTORY] Storage unavailable, RAM only");
        return;
    }
    if (xTaskCreate(worker, "history", 6144, this, 1, &task_) != pdPASS) {
        task_ = nullptr;
        Log.println("[HISTORY] Worker unavailable, RAM only");
        return;
    }
    healthy_.store(true);
    Log.printf("[HISTORY] Restored %u samples, %u events\n", live.count, live.used);
}

void HistoryStorage::update(const HistoryData& live, uint32_t now) {
    if (!task_ || busy_.load()) return;
    if (healthy_.load() && queuedRevision_ == live.revision) return;
    if (attempted_ && now - lastSave_ < (healthy_.load() ? 5000u : 30000u)) return;
    attempted_ = true;
    lastSave_ = now;
    queuedRevision_ = live.revision;
    files_.buffer = live;
    busy_.store(true);
    xTaskNotifyGive(task_);
}

void HistoryStorage::worker(void* context) {
    auto& store = *static_cast<HistoryStorage*>(context);
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (!store.busy_.load()) continue;
        const bool ok = store.files_.save(LittleFS);
        if (store.healthy_.exchange(ok) != ok)
            Log.println(ok ? "[HISTORY] Storage recovered" : "[HISTORY] Write failed");
        store.busy_.store(false);
    }
}
}
