#include "DualLogger.h"
#include "BmsService.h"
#include "BMSManager.h"

namespace Magadan {
void BmsService::begin() {
    binder_.begin(); // initializes NimBLE and loads the persistent MAC binding
    const String mac = binder_.getBoundMac();
    if (!mac.isEmpty()) {
        lastInitAttempt_=millis();
        started_=bms_init(mac);
        if(started_)Log.println("[BMS] Bound device loaded; BLE manager started");
    } else {
        Log.println("[BMS] No bound device; waiting for explicit confirmation");
    }
}
void BmsService::update(SystemSnapshot& s) {
    binder_.update();
    const String mac = binder_.getBoundMac();
    s.battery.boundDevice = !mac.isEmpty();
    if (!started_ && !mac.isEmpty() && millis()-lastInitAttempt_>=3000u) {
        lastInitAttempt_=millis();
        started_=bms_init(mac);
        if(started_)Log.println("[BMS] BLE manager started after retry");
    }
    if (!started_) return;

    bms_update();
    s.battery.bleConnected = bms_linkUp();
    s.battery.connected = bms_isConnected();
    s.battery.mosC = bms_mosTemperature();
    bms_mosLimits(s.battery.mosTripC, s.battery.mosRecoveryC);
    s.battery.mosValid = bms_chargeMos() >= 0 && bms_dischargeMos() >= 0;
    s.battery.chargerFlag = bms_chargerFlag();
    s.battery.capacityPct = bms_capacityPct();
    s.battery.frameAgeMs = bms_getLastFrameAgeMs();
    s.battery.frameFresh = s.battery.connected && s.battery.frameAgeMs <= 2500;
    s.battery.packVoltage = bms_getVoltage();
    s.battery.currentA = bms_getCurrent();
    s.battery.soc = static_cast<float>(bms_getSOC());
    s.battery.cellCount = bms_getCellCount();
    s.battery.cellMinV = INFINITY;
    s.battery.cellMaxV = -INFINITY;
    s.battery.cellVoltageLimitsValid = bms_cellVoltageProtectionLimits(s.battery.cellUvpV, s.battery.cellOvpV);
    if (bms_hasCellData()) {
        for (uint8_t i=0;i<4;i++) {
            const float v=bms_getCellVoltage(i);
            if (!isfinite(v)) { s.battery.cellMinV=s.battery.cellMaxV=NAN; break; }
            if (v<s.battery.cellMinV) s.battery.cellMinV=v;
            if (v>s.battery.cellMaxV) s.battery.cellMaxV=v;
        }
    } else s.battery.cellMinV=s.battery.cellMaxV=NAN;
    s.battery.baseProfileVerified = bms_baseProfileVerified();
    s.battery.cellLimitsApproved = bms_cellLimitsApproved();
    s.battery.profileVerified = bms_profileReady();
    s.battery.profileWarning = s.battery.profileVerified ? nullptr : bms_profileWarning();
    s.battery.chargeMosOn = bms_chargeMos() == 1;
    s.battery.dischargeMosOn = bms_dischargeMos() == 1;

    const uint8_t absent = bms_getTemperatureAbsentMask();
    s.temperatures.absentMask = absent;
    for (uint8_t i=0;i<4;++i) s.temperatures.bmsRaw[i]=bms_getRawTemperature(i);
    s.battery.checksumErrors=bms_checksumErrorCount();
    s.battery.invalidFrames=bms_invalidFrameCount();
    s.temperatures.bms[0] = bms_getTemperature();
    s.temperatures.bms[1] = bms_getTemperature2();
    s.temperatures.bms[2] = bms_getTemperature3();
    s.temperatures.bms[3] = bms_getTemperature4();
    s.temperatures.bmsAgeMs = s.battery.frameAgeMs;
    s.temperatures.bmsFresh = s.battery.frameFresh && absent == 0;
}
}
