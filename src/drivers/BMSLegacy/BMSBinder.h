#pragma once
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <Preferences.h>

class BMSBinder {
public:
    void begin();
    void update();
    const String& getBoundMac() const { return bound; }
    const String& candidate() const { return pending; }
    bool confirm(const String& address);
private:
    String bound, pending;
    uint32_t lastScan=0;
};
