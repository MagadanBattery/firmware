#pragma once
#include <Arduino.h>
#include "../../core/Telemetry.h"
#include "BMSBinder.h"

namespace Magadan {
class BmsService {
public:
    void begin();
    void update(SystemSnapshot& snapshot);
    bool hasBoundDevice() const { return !binder_.getBoundMac().isEmpty(); }
    const String& candidate() const { return binder_.candidate(); }
    bool confirmCandidate(const String& mac) { return binder_.confirm(mac); }
private:
    BMSBinder binder_;
    bool started_ = false;
    uint32_t lastInitAttempt_ = 0;
};
}
