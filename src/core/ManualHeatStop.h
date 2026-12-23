#pragma once
#include <Preferences.h>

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
}
