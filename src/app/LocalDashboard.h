#pragma once
#include <WebServer.h>
#include "../core/SafetySupervisor.h"
#include "../drivers/HeaterOutputs.h"
#include "../drivers/HistoryStorage.h"
#include "WeeklyHistory.h"
#include "SmartOTA.h"
#include "DriveDiagnostics.h"
#include "HeatScheduleService.h"
#include "../core/WeatherIntelligence.h"

namespace Magadan {
class LocalDashboard {
public:
    void begin(SystemSnapshot& s, const HeatPermit& permit, HeaterOutputs& outputs);
    void update();
    void serviceSchedule(uint32_t now);
    void pauseSchedule(){schedule_.pause("DISABLED_BY_POLICY");}
private:
    WebServer server_{80};
    SystemSnapshot* s_ = nullptr;
    const HeatPermit* permit_ = nullptr;
    HeaterOutputs* outputs_ = nullptr;
    String token_;
    String accessPassword_;
    bool authorize();
    bool active_ = false;
    History history_;
    HistoryStorage storage_;
    WeeklyHistory weekly_;
    SmartOTA ota_;
    DriveDiagnostics driveDiagnostics_;
    WeatherIntelligence weather_;
    HeatScheduleService schedule_;
    void sendSchedule();
    void scheduleCommand();
    bool mutationAuthorized();
    void sendState();
    void weatherReport();
    void sendSettings();
    void sendHistory();
    void command();
    void manualCommand();
    void manualPowerCommand();
    void resetFault();
};
}
