#pragma once
#include "../core/Telemetry.h"
#include "LocalDashboard.h"
#include "../core/HeaterControl.h"
#include "../core/SafetySupervisor.h"
#include "../drivers/HeaterOutputs.h"
#include "../drivers/BMSLegacy/BmsService.h"
#include "../drivers/Ds18b20.h"
#include "../drivers/EnvironmentSensor.h"
#include "../core/EnvironmentAnalytics.h"
#include "../drivers/InaMonitor.h"
#include "../drivers/BoardTemperature.h"
#include "../core/SourceMonitor.h"
#include <Preferences.h>

namespace Magadan {
class Application {
public:
    void begin();
    void update();
private:
    SystemSnapshot snapshot_;
    LocalDashboard dashboard_;
    SafetySupervisor safety_;
    HeaterOutputs heaterOutputs_;
    HeaterControl heaterControl_;
    BmsService bms_;
    Ds18b20 ds18b20_;
    EnvironmentSensor environment_;
    EnvironmentAnalytics environmentAnalytics_;
    InaMonitor ina_;
    BoardTemperature boardTemperature_;
    SourceMonitor source_;
    Preferences faultPrefs_;
    HeatPermit permit_;
    void readConsole();
    uint32_t lastReportMs_ = 0;
    bool lastManualMode_=false;
    bool faultPrefsReady_ = false, savedLatch_ = false;
    uint8_t savedFaultReason_ = 0;
    void reportSafety(const HeatPermit& p);
};
}
