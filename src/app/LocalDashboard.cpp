#include "LocalDashboard.h"
#include "DualLogger.h"
#include "../drivers/BMSLegacy/BMSManager.h"
#include "DashboardPage.h"
#include "SkinPage.h"
#include "TimersPage.h"
#include "WeatherPage.h"
#include "SmartOTAPage.h"
#include "SmartOTAVersion.h"
#include "../core/SourceMonitor.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <esp_system.h>
#include "../core/ManualHeatStop.h"

namespace Magadan {
namespace {
bool parseManualPower(const String& value,unsigned& out){
    if(value.isEmpty()||value.length()>3)return false;
    out=0;
    for(unsigned i=0;i<value.length();++i){
        if(value[i]<'0'||value[i]>'9')return false;
        out=out*10u+unsigned(value[i]-'0');
    }
    return out<=100;
}
String randomKey() {
    char key[17];
    snprintf(key, sizeof(key), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
    return String(key);
}

}

bool LocalDashboard::authorize() {
    // When STA is enabled for GitHub, no dashboard access from the upstream LAN.
    if(server_.client().localIP()!=WiFi.softAPIP()){server_.send(403);return false;}
    if (server_.authenticate("MagadanBattery", accessPassword_.c_str())) {
        return true;
    }
    server_.requestAuthentication(BASIC_AUTH, "MagadanBattery");
    return false;
}

bool LocalDashboard::mutationAuthorized() {
    if(!authorize())return false;
    const String host=server_.hostHeader(), address=WiFi.softAPIP().toString();
    if((host!=address&&host!=address+":80")||token_.isEmpty()||server_.header("X-Magadan-Token")!=token_){server_.send(403);return false;}
    return true;
}
void LocalDashboard::begin(SystemSnapshot& s, const HeatPermit& permit, HeaterOutputs& outputs) {
    s_ = &s;
    permit_ = &permit;
    outputs_ = &outputs;
    storage_.begin(history_.data);
    weekly_.begin(storage_.available());
    driveDiagnostics_.begin(storage_.available());
    ota_.begin(s,outputs);
    schedule_.begin();
    WiFi.mode(WIFI_AP);
    const uint64_t mac = ESP.getEfuseMac();
    char serial[17];
    snprintf(serial, sizeof(serial), "MGD-%012llX",
             static_cast<unsigned long long>(mac & 0xFFFFFFFFFFFFULL));

    const String key(serial);
    accessPassword_ = key;
    if (!WiFi.softAP("Magadan Battery", key.c_str())) {
        Serial.println("[WIFI] AP failed");
        return;
    }
    Serial.printf("[SERIAL] %s\n", key.c_str());
    Serial.println("[WIFI] SSID: Magadan Battery");
    Serial.printf("[WIFI] PASSWORD: %s\n", key.c_str());
    Serial.println("[WEB] USERNAME: MagadanBattery");
    Serial.printf("[WEB] PASSWORD: %s\n", key.c_str());
    Serial.printf("[WIFI] IP: %s\n", WiFi.softAPIP().toString().c_str());
    token_ = randomKey();
    const char* headers[] = {"X-Magadan-Token"};
    server_.collectHeaders(headers, 1);
    server_.on("/", HTTP_GET, [this]() { if (!authorize()) return;
        server_.sendHeader("Cache-Control", "no-store");
        server_.sendHeader("X-Frame-Options", "DENY");
        server_.send_P(200, "text/html; charset=utf-8", dashboardPage);
    });
    server_.on("/skin.css",HTTP_GET,[this](){
        if(!authorize())return;
        server_.sendHeader("Cache-Control","no-store");
        server_.send_P(200,"text/css; charset=utf-8",magadanSkin);
    });
    server_.on("/api/skins",HTTP_GET,[this](){
        if(!authorize())return;
        server_.sendHeader("Cache-Control","no-store");
        server_.send_P(200,"application/json; charset=utf-8",skinCatalog);
    });
    server_.on("/skins.js",HTTP_GET,[this](){
        if(!authorize())return;
        server_.sendHeader("Cache-Control","no-store");
        server_.send_P(200,"application/javascript; charset=utf-8",skinScript);
    });
    server_.on("/timers.js",HTTP_GET,[this](){
        if(!authorize())return;
        server_.sendHeader("Cache-Control","no-store");
        server_.send_P(200,"application/javascript; charset=utf-8",timersScript);
    });
    server_.on("/weather.js",HTTP_GET,[this](){
        if(!authorize())return;
        server_.sendHeader("Cache-Control","no-store");
        server_.send_P(200,"application/javascript; charset=utf-8",weatherScript);
    });
    server_.on("/api/timers",HTTP_GET,[this](){if(authorize())sendSchedule();});
    server_.on("/api/timers",HTTP_POST,[this](){if(mutationAuthorized())scheduleCommand();});
    server_.on("/api/weather-report",HTTP_POST,[this](){if(mutationAuthorized())weatherReport();});
    server_.on("/api/state", HTTP_GET, [this]() { if (!authorize()) return; sendState(); });
    server_.on("/api/bms-settings", HTTP_GET, [this]() { if (!authorize()) return; sendSettings(); });
    server_.on("/api/history", HTTP_GET, [this]() { if (!authorize()) return; sendHistory(); });
    // Diagnostic output only. No shell, no remote device commands.
    server_.on("/api/monitor", HTTP_GET, [this]() {
        if (!authorize()) return;
        const uint32_t boot = history_.data.boot;
        uint32_t since = 0;
        const String cursor = server_.arg("since");
        if (cursor.length() > 10) { server_.send(400); return; }
        if (server_.arg("boot") == String(boot) && cursor.length()) {
            char* end = nullptr;
            const unsigned long long parsed = strtoull(cursor.c_str(), &end, 10);
            if (!end || *end || parsed > 0xffffffffULL || cursor[0]=='-') { server_.send(400); return; }
            since=static_cast<uint32_t>(parsed);
        }
        static char payload[2049];
        uint32_t next=0; bool dropped=false;
        Log.monitorRead(since,payload,sizeof(payload),next,dropped);
        server_.sendHeader("Cache-Control","no-store");
        server_.sendHeader("X-Magadan-Boot",String(boot));
        server_.sendHeader("X-Magadan-Next",String(next));
        server_.sendHeader("X-Magadan-Dropped",dropped?"1":"0");
        server_.send(200,"text/plain; charset=utf-8",String(payload));
    });
    server_.on("/api/diagnostics", HTTP_GET, [this]() { if(authorize()) driveDiagnostics_.send(server_); });
    server_.on("/api/heat", HTTP_POST, [this]() { if (!authorize()) return; command(); });
    server_.on("/api/manual-heat",HTTP_POST,[this](){if(mutationAuthorized())manualCommand();else Log.println("[MANUAL] Request authorization rejected");});
    server_.on("/api/manual-power",HTTP_POST,[this](){if(mutationAuthorized())manualPowerCommand();});
    server_.on("/api/fault-reset", HTTP_POST, [this]() { if (!authorize()) return; resetFault(); });
    server_.on("/update",HTTP_GET,[this](){if(!authorize())return; server_.sendHeader("Cache-Control","no-store");server_.sendHeader("X-Frame-Options","DENY");server_.send_P(200,"text/html; charset=utf-8",smartOtaPage);});
    server_.on("/api/ota",HTTP_GET,[this](){if(authorize())ota_.state(server_);});
    server_.on("/api/ota/manifest",HTTP_POST,[this](){if(!mutationAuthorized())return;if(s_->resetLock){server_.send(409);return;}ota_.manifest(server_);});
    server_.on("/api/ota/chunk",HTTP_POST,[this](){if(mutationAuthorized())ota_.chunk(server_);});
    server_.on("/api/ota/finish",HTTP_POST,[this](){if(mutationAuthorized())ota_.finish(server_);});
    server_.on("/api/ota/action",HTTP_POST,[this](){if(!mutationAuthorized())return;if(s_->resetLock){server_.send(409);return;}ota_.action(server_);});
    server_.on("/api/week",HTTP_GET,[this](){if(authorize())weekly_.send(server_);});
    server_.on("/api/clock",HTTP_POST,[this](){if(!mutationAuthorized())return; const String epoch=server_.arg("epoch");char* end=nullptr;unsigned long long t=strtoull(epoch.c_str(),&end,10);if(!end||*end||!weekly_.sync(t)){server_.send(400);return;}server_.send(204);});
    server_.begin();
    active_ = true;
}

void LocalDashboard::resetFault() {
    const String host = server_.hostHeader();
    const String address = WiFi.softAPIP().toString();
    if ((host != address && host != address + ":80") || token_.isEmpty() ||
        server_.header("X-Magadan-Token") != token_) { server_.send(403); return; }
    if (s_->otaInProgress || s_->resetLock) { server_.send(409); return; }
    s_->resetLock=true;
    schedule_.pause();
    s_->manualHeat.cancel();
    outputs_->allOff();
    s_->faultResetRequested = true;
    token_ = randomKey();
    server_.send(204);
}

void LocalDashboard::sendSettings() {
    // Only the existing whitelist of decoded fields. No BLE commands or credentials.
    server_.sendHeader("Cache-Control", "no-store");
    if (!bms_hasSettings() || !s_->battery.frameFresh) {
        server_.send(503);
        return;
    }
    const String json = bms_getSettingsJson();
    if (json.isEmpty() || !bms_hasSettings()) {
        server_.send(503);
        return;
    }
    server_.send(200, "application/json", json);
}

void LocalDashboard::command() {
    const String host = server_.hostHeader();
    const String address = WiFi.softAPIP().toString();
    if ((host != address && host != address + ":80") || token_.isEmpty() ||
        server_.header("X-Magadan-Token") != token_) {
        server_.send(403);
        return;
    }
    const String value = server_.arg("enabled");
    if (value != "0" && value != "1") {
        server_.send(400);
        return;
    }
    if (value == "1" && (!outputs_->ready() || s_->resetLock || s_->otaInProgress)) {
        server_.send(409);
        return;
    }
    s_->manualHeat.cancel();
    s_->manualStopReason=value=="0"?"OPERATOR_STOP":"NONE";
    outputs_->allOff();
    if (value == "0") {
        if(server_.arg("scope")!="session")schedule_.pause();
        s_->heatingEnabled=false;
        if (!saveHeatEnabled(false)) { token_=randomKey(); server_.send(503); return; }
    } else {
        if (!saveHeatEnabled(true)) {
            s_->heatingEnabled=false;
            outputs_->allOff();
            token_=randomKey(); server_.send(503); return;
        }
        s_->heatingEnabled=true;
    }
    token_ = randomKey();
    server_.send(204);
}

void LocalDashboard::serviceSchedule(uint32_t now) {
    const int index=schedule_.dueSlot(*s_,now);
    if(index<0)return;
    const auto& slot=schedule_.calendar.config.slots[index];
    outputs_->allOff();
    if(startManualHeat(*s_,now,slot.duration,slot.power)){
        schedule_.status="STARTED";
        Log.printf("[SCHEDULE] Slot %d started: %u min, %u%%; live safety qualification required\n",index+1,slot.duration,slot.power);
    }else{
        schedule_.status="SKIPPED";
        Log.printf("[SCHEDULE] Slot %d rejected\n",index+1);
    }
}

void LocalDashboard::sendSchedule(){
    StaticJsonDocument<1536> doc;
    doc["armed"]=schedule_.calendar.armed();
    doc["status"]=schedule_.status;
    const uint64_t epoch=time(nullptr);
    if(HeatSchedule::validClock(epoch))doc["epoch"]=epoch;
    else doc["epoch"]=nullptr;
    auto slots=doc.createNestedArray("slots");
    for(const auto& slot:schedule_.calendar.config.slots){
        auto v=slots.createNestedObject();
        v["enabled"]=bool(slot.enabled);v["hour"]=slot.hour;v["minute"]=slot.minute;
        v["days"]=slot.days;v["duration"]=slot.duration;v["power"]=slot.power;
    }
    String json;serializeJson(doc,json);server_.sendHeader("Cache-Control","no-store");
    server_.send(200,"application/json",json);
}

void LocalDashboard::scheduleCommand(){
    const String action=server_.arg("action");
    if(action=="pause"){schedule_.pause();sendSchedule();return;}
    if(s_->otaInProgress||s_->resetLock){server_.send(409,"application/json","{\"error\":\"RESET_LOCK\"}");return;}
    auto number=[&](const char* key,uint32_t limit,uint32_t& result){
        const String v=server_.arg(key);
        if(v.isEmpty()||v.length()>10)return false;
        uint64_t n=0;
        for(unsigned i=0;i<v.length();i++){if(v[i]<'0'||v[i]>'9')return false;n=n*10u+unsigned(v[i]-'0');if(n>limit)return false;}
        result=uint32_t(n);return true;
    };
    if(action=="save"){
        uint32_t i,h,m,d,duration,power,enabled;
        if(!number("slot",3,i)||!number("hour",23,h)||!number("minute",59,m)||
           !number("days",127,d)||!number("duration",60,duration)||!number("power",100,power)||
           !number("enabled",1,enabled)||duration<10||(enabled&&!power)){
            server_.send(400,"application/json","{\"error\":\"INVALID_TIMER\"}");return;
        }
        auto next=schedule_.calendar.config;
        auto& slot=next.slots[i];slot.enabled=enabled;slot.hour=h;slot.minute=m;slot.days=d;slot.duration=duration;slot.power=power;
        if(!schedule_.save(next)){server_.send(503,"application/json","{\"error\":\"NVS_WRITE_FAILED\"}");return;}
        sendSchedule();return;
    }
    if(action=="arm"){
        uint32_t epoch;
        if(!number("epoch",UINT32_MAX,epoch)||!weekly_.sync(epoch)||!schedule_.arm(epoch,millis())){
            server_.send(409,"application/json","{\"error\":\"CLOCK_ERROR\"}");return;
        }
        sendSchedule();return;
    }
    server_.send(400);
}

void LocalDashboard::manualCommand(){
    const String value=server_.arg("minutes");
    auto reject=[&](int status,const char* why){
        Log.printf("[MANUAL] Request rejected: %s\n",why);
        String body="{\"error\":\"";body+=why;body+="\"}";
        server_.send(status,"application/json",body);
    };
    if(value.length()!=2 || value[0]<'0' || value[0]>'9' ||
       value[1]<'0' || value[1]>'9'){reject(400,"INVALID_TIMER");return;}
    const unsigned minutes=(value[0]-'0')*10u+(value[1]-'0');
    if(minutes<ManualHeatTimer::minMinutes || minutes>ManualHeatTimer::maxMinutes){
        reject(400,"INVALID_TIMER");return;
    }
    unsigned power=ManualHeatTimer::defaultPower;
    // Reject old cached normalized-power UIs rather than interpreting their
    // "100%" as a new full-power request. Legacy timer-only starts stay at 25%.
    if(server_.hasArg("power")){
        if(server_.arg("scale")!="absolute"){reject(400,"POWER_SCALE");return;}
        if(!parseManualPower(server_.arg("power"),power)){reject(400,"INVALID_POWER");return;}
    }
    if(!outputs_->ready()){reject(409,"PWM_FAULT");return;}
    if(s_->resetLock){reject(409,"RESET_LOCK");return;}
    if(s_->otaInProgress){reject(409,"OTA");return;}
    if(s_->manualHeat.active(millis())){reject(409,"ALREADY_RUNNING");return;}
    outputs_->allOff();
    s_->driverReady=outputs_->ready();
    if(!startManualHeat(*s_,millis(),minutes,power)){
        s_->manualStopReason="NVS_WRITE_FAILED";
        token_=randomKey();reject(503,"NVS_WRITE_FAILED");return;
    }
    Log.printf("[MANUAL] Timer started: %u min, %u%% absolute PWM; awaiting live safety qualification\n",minutes,power);
    token_=randomKey();
    StaticJsonDocument<256> result;
    result["accepted"]=true;result["remainingSec"]=minutes*60u;result["token"]=token_;
    result["power"]=s_->manualHeat.powerPct;result["requestedDuty"]=s_->manualHeat.requestedDuty();
    String json;serializeJson(result,json);server_.send(200,"application/json",json);
}

void LocalDashboard::manualPowerCommand() {
    if(server_.arg("scale")!="absolute"){
        server_.send(400,"application/json","{\"error\":\"POWER_SCALE\"}");return;
    }
    unsigned power=0;
    if(!parseManualPower(server_.arg("power"),power)){
        server_.send(400,"application/json","{\"error\":\"INVALID_POWER\"}");return;
    }
    if(s_->resetLock||s_->otaInProgress||!outputs_->ready()||
       !s_->manualHeat.adjust(millis(),power)){
        server_.send(409,"application/json","{\"error\":\"NO_MANUAL_SESSION\"}");return;
    }
    // Change only the RAM setpoint of an already active session. It cannot
    // restart a stopped timer or alter any safety/profile limits.
    // Keep the current authenticated token valid for a concurrent STOP.
    // STOP always invalidates it and cancels the session, so delayed power
    // writes cannot restart heating or extend the timer.
    Log.printf("[MANUAL] Power requested: %u%% absolute PWM (duty %u)\n",
               power,s_->manualHeat.requestedDuty());
    StaticJsonDocument<256> result;result["accepted"]=true;result["token"]=token_;
    result["power"]=s_->manualHeat.powerPct;result["requestedDuty"]=s_->manualHeat.requestedDuty();
    String json;serializeJson(result,json);server_.send(200,"application/json",json);
}

void LocalDashboard::weatherReport() {
    // Diagnostic input only. Same-origin authenticated dashboard; never a heat command.
    auto getFloat=[&](const char* name,float& out){
        const String v=server_.arg(name);
        if(v.isEmpty()||v.length()>16)return false;
        char* end=nullptr;out=strtof(v.c_str(),&end);
        return end!=v.c_str()&&!*end&&isfinite(out);
    };
    auto getUint=[&](const char* name,uint32_t& out){
        const String v=server_.arg(name);
        if(v.isEmpty()||v.length()>10)return false;
        uint64_t n=0;
        for(unsigned i=0;i<v.length();++i){
            if(v[i]<'0'||v[i]>'9')return false;
            n=n*10u+unsigned(v[i]-'0');
        }
        if(n>UINT32_MAX)return false;
        out=uint32_t(n);return true;
    };
    WeatherReport r;
    if(!getFloat("outdoor",r.outdoorC)||!getFloat("minimum",r.next6hMinC)||
       !getUint("age",r.ageSec)||!getUint("tag",r.tag)||
       !weather_.accept(r,millis())){server_.send(400);return;}
    server_.send(204);
}

void LocalDashboard::sendState() {
    const auto& s = *s_;
    const auto& p = *permit_;
    const auto& b = s.battery;
    // The local WebServer dispatches on the main loop, not concurrently.
    // Reuse storage to avoid increasing the ESP32 loop task stack on each poll.
    static StaticJsonDocument<4608> doc;
    doc.clear();
    const uint32_t now=millis();
    const auto display=displayTemperatures(s,now);
    uint8_t applied[3];
    for(unsigned i=0;i<3;++i) applied[i]=outputs_->applied(i);
    const float heaterW=estimatedHeaterW(s,applied,now);
    const auto forecast=forecastCharge(history_.data,s,p,display,heaterW,now);
    doc["heaterW"]=heaterW;
    doc["correction"]=display.correction;
    doc["tempMode"]=displayModeName(display.mode);
    const auto comp=temperatureCompensation(s,now);
    doc["build"]=MB_OTA_BUILD;
    doc["weatherTag"]=weather_.tag(now);
    doc["weatherRisk"]=weather_.risk(s,now,p.reserve);
    doc["compInhibit"]=comp.inhibitHeat;
    doc["inaDiff"]=s.ina.fresh ? fabsf(s.ina.volts[0]-s.ina.volts[1]) : NAN;
    doc["tempInvalidMask"]=s.temperatures.absentMask;
    doc["tempsFresh"]=s.temperatures.bmsFresh;
    doc["tempAgeMs"]=s.temperatures.bmsAgeMs;
    doc["estimatedMin"]=display.minimum;
    doc["margin"]=s.condensationMarginC;
    doc["etaMin"]=forecast.minutes;
    doc["etaRate"]=forecast.rate;
    doc["etaWindows"]=forecast.windows;
    doc["etaStatus"]=forecast.status;
    doc["ms"] = millis();
    doc["token"] = token_;
    doc["rev"] = history_.data.revision;
    doc["weekRev"]=weekly_.revision();
    doc["week"]=weekly_.week();
    doc["weekClock"]=validEpoch(time(nullptr));
    doc["boot"] = history_.data.boot;
    doc["storage"] = storage_.available();
    doc["electronicsOk"] = electronicsOk(s.temperatures);
    doc["ble"] = b.bleConnected;
    doc["bound"] = b.boundDevice;
    doc["frameAgeMs"] = b.frameAgeMs;
    doc["inaFresh"] = s.ina.fresh && now-s.ina.sampledMs<=1250;
    doc["envFresh"] = s.environmentFresh;
    doc["otaActive"] = s.otaInProgress;
    doc["pwmRecoveries"] = outputs_->deadlineExpirations();
    doc["coldRecovery"] = coldRecovery(s,now);
    doc["coldCharge"] = coldChargeStatus(s,now);
    doc["chipTemp"] = s.boardTempFresh && now-s.boardTempSampleMs<=5000u ? s.boardTempC : NAN;
    doc["chipFirstTemp"] = s.boardBootTempValid ? s.boardBootTempC : NAN;
    doc["fresh"] = b.frameFresh;
    doc["soc"] = b.frameFresh ? b.soc : NAN;
    doc["v"] = b.frameFresh ? b.packVoltage : NAN;
    doc["a"] = b.frameFresh ? b.currentA : NAN;
    doc["w"] = b.frameFresh ? b.packVoltage*b.currentA : NAN;
    doc["source"] = sourceName(s.externalSource);
    doc["enabled"] = s.heatingEnabled;
    doc["scheduleArmed"]=schedule_.calendar.armed();
    doc["manualActive"] = s.manualHeat.active(now);
    doc["manualStopReason"] = s.manualStopReason;
    doc["manualRemainingSec"] = (s.manualHeat.remainingMs(now)+999u)/1000u;
    doc["manualMaxDuty"] = ManualHeatTimer::maxDuty;
    doc["manualPower"] = s.manualHeat.powerPct;
    doc["manualRequestedDuty"] = s.manualHeat.requestedDuty();
    doc["heatMode"] = heatModeName(p.mode);
    doc["cellVoltageFresh"] = b.frameFresh&&isfinite(b.cellMinV)&&isfinite(b.cellMaxV);
    doc["cellMinV"] = b.frameFresh?b.cellMinV:NAN;
    doc["cellMaxV"] = b.frameFresh?b.cellMaxV:NAN;
    doc["cellVoltageLimits"] = b.cellVoltageLimitsValid;
    doc["tempGrace"] = p.graceRemainingMs!=0;
    doc["driver"] = outputs_->ready();
    doc["reason"] = heatBlockName(outputs_->ready() ? p.reason : HeatBlock::Driver);
    doc["demand"] = p.preheatDemand;
    doc["battery"] = p.onBattery;
    doc["reserve"] = p.reserve;
    doc["faultLatched"] = p.criticalLatched;
    doc["faultReason"] = p.criticalLatched ? heatBlockName(p.latchedReason) : nullptr;
    doc["faultStableMs"] = p.faultStableMs;
    doc["profile"] = b.profileVerified;
    doc["baseProfile"] = b.baseProfileVerified;
    doc["cellLimits"] = b.cellLimitsApproved;
    doc["profileWarning"] = b.profileWarning;
    doc["profileCode"] = b.profileWarning ? "BMS_PROFILE" : nullptr;
    doc["minimumC"] = p.bmsMinimumC;
    doc["humidity"] = s.environmentFresh ? s.humidityPct : NAN;
    doc["dew"] = s.dewPointC;
    doc["risk"] = s.condensationRisk;
    float values[HistoryData::series];
    temperatures(s, values);
    auto temps = doc.createNestedArray("t");
    for (float v : values) temps.add(v);
    auto zones = doc.createNestedArray("zones");
    auto pwm = doc.createNestedArray("pwm");
    for (unsigned i = 0; i < 3; ++i) {
        zones.add(heatBlockName(p.zone[i]));
        pwm.add(outputs_->applied(i));
    }
    auto ina = doc.createNestedArray("ina");
    for (float v : s.ina.volts) ina.add(s.ina.fresh ? v : NAN);
    String json;
    if (doc.overflowed() || serializeJson(doc, json) != measureJson(doc)) {
        server_.send(503);
        return;
    }
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "application/json", json);
}

void LocalDashboard::sendHistory() {
    // A GET is repeatable and never acknowledges or removes any measurements.
    const auto& data = history_.data;
    server_.sendHeader("Cache-Control", "no-store");
    server_.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server_.send(200, "application/json", "");
    String part = R"({"schema":1,"columns":["cell1","cell2","cell3","cell4","left","right","bottom","electronics","bms","air"],"unit":"0.1C","extras":["correction10","tempMode","averageHeaterW10"],"boot":)";
    part += data.boot;
    part += ",\"rev\":";
    part += data.revision;
    part += ",\"samples\":[";
    part.reserve(1100);
    for (unsigned i = 0; i < data.count; ++i) {
        const auto& entry = data.oldestFirst(i);
        if (i) part += ',';
        part += '[';
        part += entry.at;
        for (auto v : entry.values) {
            part += ',';
            if (v == INT16_MIN) part += "null";
            else part += v;
        }
        part += ',';
        part += entry.boot;
        part += ',';
        part += entry.id;
        const auto& meta=data.metaOldestFirst(i);
        part += ',';
        if(meta.correction10==INT16_MIN) part+="null"; else part+=meta.correction10;
        part += ',';
        part += unsigned(meta.mode);
        part += ',';
        if(meta.heatW10==UINT16_MAX) part+="null"; else part+=meta.heatW10;
        part += ']';
        if (part.length() > 900) { server_.sendContent(part); part = ""; }
    }
    part += "],\"events\":[";
    for (unsigned i = 0; i < data.used; ++i) {
        const auto& entry = data.newestFirst(i);
        if (i) part += ',';
        part += '[';
        part += entry.at;
        part += ",\"";
        part += entry.text;
        part += "\",";
        part += unsigned(entry.zone);
        part += ',';
        part += entry.boot;
        part += ',';
        part += entry.id;
        part += ']';
        if (part.length() > 900) { server_.sendContent(part); part = ""; }
    }
    part += "]}";
    server_.sendContent(part);
    server_.sendContent("");
}

void LocalDashboard::update() {
    uint8_t mask = 0;
    for (unsigned z=0; z<3; ++z) if (outputs_->applied(z)) mask |= 1u << z;
    const uint32_t now = millis();
    uint8_t duty[3];
    for(unsigned i=0;i<3;++i) duty[i]=outputs_->applied(i);
    weather_.tick(now);
    driveDiagnostics_.record(*s_, *permit_, duty, now);
    history_.record(*s_, *permit_, mask, duty, now);
    storage_.update(history_.data, now);
    weekly_.update(*s_,now);
    ota_.tick(active_);
    if (active_) server_.handleClient();
}
}
