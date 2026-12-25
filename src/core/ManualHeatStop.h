#pragma once
#include <Preferences.h>
#include "Telemetry.h"

namespace Magadan {
inline bool loadHeatEnabled() {
    Preferences prefs;
    if (!prefs.begin("mb-heat",false)) return false;
    const bool enabled=!prefs.getBool("off",false);
    prefs.end();
    return enabled;
}
inline bool saveHeatEnabled(bool enabled) {
    Preferences prefs;
    if (!prefs.begin("mb-heat",false)) return false;
    const bool ok=prefs.putBool("off",!enabled)==1;
    prefs.end();
    return ok;
}
// Persist AUTO OFF before entering the RAM-only manual timer. It stays OFF
// when the timer ends, during OTA, and across any unexpected reset.
inline bool startManualHeat(SystemSnapshot& s,uint32_t now,unsigned minutes,unsigned power=ManualHeatTimer::defaultPower) {
    if(s.otaInProgress || s.resetLock || !s.driverReady ||
        minutes<ManualHeatTimer::minMinutes || minutes>ManualHeatTimer::maxMinutes || power>100 ||
        s.manualHeat.active(now)) return false;
    s.heatingEnabled=false;
    if(!saveHeatEnabled(false))return false;
    const bool started=s.manualHeat.start(now,minutes,power);
    if(started)s.manualStopReason="NONE";
    return started;
}
}
