#pragma once
#include "../core/History.h"

namespace Magadan {
// Write the other slot and verify the closed file before advancing the cursor.
class HistoryFiles {
public:
    template<class Filesystem>
    bool restore(Filesystem& fs, HistoryData& live) {
        bool found = false;
        for (int i=0; i<2; ++i) {
            if (!fs.exists(path(i))) continue;
            found = true;
            if (!read(fs, i)) continue;
            if (current_ < 0 || int32_t(buffer.revision - live.revision) > 0) {
                live = buffer;
                current_ = i;
            }
        }
        // Never overwrite an unreadable or incompatible v2 archive.
        if (found) return current_ >= 0;
        // First v2 boot: copy the newest CRC-valid v1 archive into RAM.
        // Leave both legacy files intact for rollback.
        bool legacyFound=false, legacyOk=false;
        for (int i=0;i<2;++i) {
            const char* old=i ? "/mb6-history-b.bin" : "/mb6-history-a.bin";
            if (!fs.exists(old)) continue;
            legacyFound=true;
            auto file=fs.open(old,"r");
            constexpr size_t prefix=offsetof(HistoryData,metadata);
            uint32_t crc=0;
            if (!file || file.size()!=prefix+sizeof(crc) ||
                file.read(reinterpret_cast<uint8_t*>(&buffer),prefix)!=prefix ||
                file.read(reinterpret_cast<uint8_t*>(&crc),sizeof(crc))!=sizeof(crc) ||
                buffer.format!=HistoryData::legacyVersion ||
                buffer.checksumPrefix(prefix)!=crc) continue;
            for (auto& m:buffer.metadata) m={};
            buffer.format=HistoryData::version;
            buffer.crc=buffer.checksum();
            if (!buffer.valid()) continue;
            if (!legacyOk || int32_t(buffer.revision-live.revision)>0) {
                live=buffer;legacyOk=true;
            }
        }
        return !legacyFound || legacyOk;
    }
    template<class Filesystem>
    bool save(Filesystem& fs) {
        const int slot = current_ == 0 ? 1 : 0;
        const uint32_t expected = buffer.crc = buffer.checksum();
        auto file = fs.open(path(slot), "w");
        if (!file) return false;
        const size_t n = file.write(reinterpret_cast<const uint8_t*>(&buffer), sizeof(buffer));
        file.close();
        if (n != sizeof(buffer) || !read(fs, slot) || buffer.crc != expected) return false;
        current_ = slot;
        return true;
    }
    HistoryData buffer;
private:
    int current_ = -1;
    static const char* path(int i) { return i ? "/mb6-history2-b.bin" : "/mb6-history2-a.bin"; }
    template<class Filesystem>
    bool read(Filesystem& fs, int slot) {
        auto file = fs.open(path(slot), "r");
        return file && file.size() == sizeof(buffer) &&
            file.read(reinterpret_cast<uint8_t*>(&buffer), sizeof(buffer)) == sizeof(buffer) &&
            buffer.valid();
    }
};
}
