#include "DualLogger.h"
#include "Application.h"
#include <Arduino.h>
#include <algorithm>
#include <esp_system.h>
#include "../core/ManualHeatStop.h"
#include "SmartOTA.h"
#include "../core/SafetySupervisor.h"
#include "../../include/BuildConfig.h"

namespace Magadan {
void Application::begin() {
    Serial.begin(115200);
    heaterOutputs_.begin();
    smartOtaEarlyBoot();
    boardTemperature_.begin(snapshot_);
    snapshot_.heatingEnabled = loadHeatEnabled();
    faultPrefsReady_ = faultPrefs_.begin("mb-fault", false);
    if (faultPrefsReady_) {
        savedLatch_ = faultPrefs_.getBool("latched", false);
        savedFaultReason_ = faultPrefs_.getUChar("reason", static_cast<uint8_t>(HeatBlock::None));
        // Remove the obsolete raw mask. Legacy fault reason 19 is migrated once.
        faultPrefs_.remove("alarm");
        if (savedLatch_ && savedFaultReason_ == 19) {
            faultPrefs_.putBool("latched", false);
            faultPrefs_.putUChar("reason", static_cast<uint8_t>(HeatBlock::None));
            savedLatch_ = false;
            savedFaultReason_ = static_cast<uint8_t>(HeatBlock::None);
            Log.println("[FAULT] Legacy BMS alarm latch cleared; independent safety checks remain active");
        } else if (savedLatch_) {
            safety_.restoreCriticalLatch(static_cast<HeatBlock>(savedFaultReason_));
        }
    }
    snapshot_.faultStorageReady = faultPrefsReady_;
    bms_.begin();
    // DS18B20 permanently retired; report unavailable, not fabricated temperatures.
    snapshot_.temperatures.probesFresh = false;
    snapshot_.temperatures.probesAgeMs = 0xffffffffu;
    for (unsigned i = 0; i < 4; ++i) snapshot_.temperatures.probes[i] = NAN;
    Log.println("[DS18B20] RETIRED; BMS temperature control only");
    environment_.begin();
    dashboard_.begin(snapshot_, permit_, heaterOutputs_);
    Log.printf("\n[MagadanBattery] %s | %s\n", MAGADAN_FW_VERSION, MAGADAN_BOARD_NAME);
    Log.println("[SAFETY] AUTOMOTIVE: manual STOP persists across reboot; HEAT ON explicitly resumes.");
    Log.println("[HEAT CURVE] AUTO only with external voltage >=13.6V, SOC >20%, ENV <+15C; independent output safety retained; MANUAL 10..60 min, PWM 0..100%; calendar auto-start disabled");
}

void Application::readConsole() {
    static char line[40];
    static size_t length = 0;
    for (unsigned n = 0; n < sizeof(line) && Serial.available(); ++n) {
        const int c = Serial.read();
        if (c == '\n' || c == '\r') {
            if (length && length < sizeof(line)) {
                line[length] = 0;
                if (!strcmp(line, "HEAT OFF")) {
                    dashboard_.pauseSchedule();
                    snapshot_.heatingEnabled=false;
                    snapshot_.manualHeat.cancel();
                    heaterOutputs_.allOff();
                    if (!saveHeatEnabled(false)) Log.println("[SAFETY] STOP active; NVS save failed");
                } else if (!strcmp(line, "HEAT ON")) {
                    if (heaterOutputs_.ready() && !snapshot_.resetLock && !snapshot_.otaInProgress) {
                        snapshot_.manualHeat.cancel();
                        heaterOutputs_.allOff();
                        snapshot_.heatingEnabled=saveHeatEnabled(true);
                    }
                } else if (!strncmp(line,"HEAT MANUAL ",12)) {
                    const char* number=line+12;
                    if(strlen(number)==2 && number[0]>='0' && number[0]<='9' &&
                       number[1]>='0' && number[1]<='9') {
                        const unsigned minutes=(number[0]-'0')*10u+(number[1]-'0');
                        snapshot_.driverReady=heaterOutputs_.ready();
                        if(!snapshot_.manualHeat.active(millis())) {
                            heaterOutputs_.allOff();
                            if(startManualHeat(snapshot_,millis(),minutes)) {
                                heaterControl_=HeaterControl{};safety_.requireRecovery();
                                Log.printf("[MANUAL] Timer started: %u min\n",minutes);
                            } else Log.println("[MANUAL] Start rejected");
                        }
                    }
                } else if (!strcmp(line, "FAULT RESET") && !snapshot_.otaInProgress) {
                    snapshot_.resetLock=true;
                    snapshot_.faultResetRequested=true;
                    heaterOutputs_.allOff();
                }
                else if (!strncmp(line, "BIND ", 5)) bms_.confirmCandidate(String(line + 5));
            }
            length = 0;
        } else if (c < 32 || c > 126) length = sizeof(line);
        else if (length < sizeof(line)) line[length++] = char(c);
    }
}

void Application::update() {
    auto& s = snapshot_;
    readConsole();
    const bool rebootRequested=s.faultResetRequested && !s.otaInProgress;
    if (rebootRequested) {
        s.resetLock=true;
        s.manualHeat.cancel();
        heaterOutputs_.allOff();
    }
    s.faultResetRequested=false;
    boardTemperature_.update(s,millis());
    environment_.update(s, millis());
    ina_.update(s.ina, millis());
    bms_.update(s);
    const uint32_t beforeDs = millis();
    // No OneWire poll: individual mat temperatures are not measured.
    const uint32_t now = millis();
    const uint32_t elapsed = now - beforeDs;
    if (s.battery.frameFresh) {
        s.battery.frameAgeMs += elapsed;
        s.temperatures.bmsAgeMs = s.battery.frameAgeMs;
        if (s.battery.frameAgeMs > 2500) s.battery.frameFresh = s.temperatures.bmsFresh = false;
    }
    if (s.temperatures.probesFresh) {
        s.temperatures.probesAgeMs += elapsed;
        if (s.temperatures.probesAgeMs > 2500) s.temperatures.probesFresh = false;
    }
    source_.update(s, now);
    if(s.manualHeat.durationMs && !s.manualHeat.active(now)) {
        s.manualHeat.cancel();s.manualStopReason="TIMEOUT";
        heaterOutputs_.allOff();
        heaterControl_=HeaterControl{};safety_.requireRecovery();
        Log.println("[MANUAL] Timer expired; heating OFF");
    }
    s.driverReady = heaterOutputs_.ready();
    dashboard_.serviceSchedule(now);
    // A mode change is a fresh start, not a continuation of old PWM duty.
    if(s.manualHeat.active(now)!=lastManualMode_) {
        lastManualMode_=s.manualHeat.active(now);
        heaterControl_=HeaterControl{};safety_.requireRecovery();
    }
    if (heaterOutputs_.consumeDeadlineExpiry()) {
        heaterControl_ = HeaterControl{};
        safety_.requireRecovery();
        Log.println("[RECOVERY] PWM lease expired; outputs OFF, requalifying");
    }
    if (rebootRequested) safety_.requestCriticalReset();
    permit_ = safety_.evaluate(s, now);
    if(permit_.manualMode && (permit_.reason==HeatBlock::SocLimit ||
        permit_.reason==HeatBlock::ManualLowVoltage ||
        permit_.reason==HeatBlock::ManualTemperature)){
        // End the session rather than repeatedly restarting as voltage
        // recovers after a cutoff. AUTO remains intentionally disabled.
        s.manualStopReason=heatBlockName(permit_.reason);s.manualHeat.cancel();
        heaterOutputs_.allOff();heaterControl_=HeaterControl{};safety_.requireRecovery();
        Log.printf("[MANUAL] Session ended: %s\n",s.manualStopReason);
    }
    heaterControl_.update(s, permit_, now);
    // Expire PWM independently if BLE, I2C or a slow HTTP client stalls loop().
    uint32_t validMs = 0;
    if (permit_.allowed) {
        validMs = std::min<uint32_t>(750, 2501 - s.battery.frameAgeMs);
        validMs = std::min<uint32_t>(validMs, 2501 - s.temperatures.bmsAgeMs);
        validMs = std::min<uint32_t>(validMs, 1251 - (now - s.ina.sampledMs));
        if(permit_.manualMode)validMs=std::min<uint32_t>(validMs,s.manualHeat.remainingMs(now));
        else if(permit_.mode==HeatMode::ChargePreheat)
            validMs=std::min<uint32_t>(validMs,5001u-(now-s.environmentSampleMs));
        if(permit_.graceRemainingMs)validMs=std::min<uint32_t>(validMs,permit_.graceRemainingMs);
    }
    if (!heaterOutputs_.apply(permit_, heaterControl_.duty, validMs)) {
        s.driverReady = false;
        permit_ = safety_.evaluate(s, now);
        heaterControl_.update(s, permit_, now);
    }
    if (faultPrefsReady_ && (savedLatch_ != safety_.criticalLatched() ||
        savedFaultReason_ != static_cast<uint8_t>(safety_.latchedReason()))) {
        const bool latch = safety_.criticalLatched();
        const uint8_t reason = static_cast<uint8_t>(safety_.latchedReason());
        if (faultPrefs_.putBool("latched", latch) != 1 ||
            faultPrefs_.putUChar("reason", reason) != 1) {
            s.faultStorageReady = false;
            permit_ = safety_.evaluate(s, now);
            heaterControl_.update(s, permit_, now);
            heaterOutputs_.apply(permit_, heaterControl_.duty, 0);
            Log.println("[FAULT] NVS write failed; heating locked OFF");
        } else {
            savedLatch_ = latch;
            savedFaultReason_ = reason;
        }
    }
    if (rebootRequested) {
        heaterOutputs_.allOff();
        Log.println("[RESET] Restarting controller; PWM=0. Manual STOP remains saved.");
        Serial.flush();
        delay(150); // allow HTTP acknowledgement before Wi-Fi disconnects
        esp_restart();
        return;
    }
    environmentAnalytics_.update(s);
    reportSafety(permit_);
    dashboard_.update();
}
void Application::reportSafety(const HeatPermit& p) {
    const uint32_t now=millis();
    if (now-lastReportMs_ < 5000) return;
    lastReportMs_=now;
    Log.printf("[BMS] connected=%u fresh=%u V=%.3f I=%.3f SOC=%.0f cells=%u age=%lu ms\n",
                  snapshot_.battery.connected, snapshot_.battery.frameFresh,
                  snapshot_.battery.packVoltage, snapshot_.battery.currentA,
                  snapshot_.battery.soc, snapshot_.battery.cellCount,
                  static_cast<unsigned long>(snapshot_.battery.frameAgeMs));
    const auto& t = snapshot_.temperatures;
    Log.printf("[BMS TEMP] fresh=%u CELL1=%.2f CELL2=%.2f CELL3=%.2f CELL4=%.2f\n",t.bmsFresh,t.bms[3],t.bms[1],t.bms[0],t.bms[2]);
    // Raw BMS values remain available; the compensation is estimated.
    {
        const auto comp = temperatureCompensation(snapshot_, now);
        Log.printf(
            "[TEMP COMP] mode=%s delta=%.3f correction=%.2f guard=%.2f inhibit=%u "
            "CELL1=%.2f CELL2=%.2f CELL3=%.2f CELL4=%.2f\n",
            comp.mode, comp.delta, comp.correction, comp.guardC,
            static_cast<unsigned>(comp.inhibitHeat),
            t.bms[3] + comp.correction, t.bms[1] + comp.correction,
            t.bms[0] + comp.correction, t.bms[2] + comp.correction
        );
    }
    Log.printf("[MAT TEMP] fresh=%u LEFT=%.2f RIGHT=%.2f BOTTOM=%.2f END=%.2f\n",t.probesFresh,
                  t.probes[probeForZone[0]], t.probes[probeForZone[1]],
                  t.probes[probeForZone[2]], t.probes[electronicsProbe]);
    Log.printf("[INA] fresh=%u CH1=%.3f CH2=%.3f CH3=%.3f\n",snapshot_.ina.fresh,snapshot_.ina.volts[0],snapshot_.ina.volts[1],snapshot_.ina.volts[2]);
        Log.printf("[SOURCE] %s\n",sourceName(snapshot_.externalSource));
    Log.printf("[SOURCE AUTO] algorithm=%s pulses=%u lastReset=%s gaps=%lu fast=%lu\n",
        source_.algorithmName(),
        source_.smartPulseCount(),
        source_.lastSourceReset(),
        static_cast<unsigned long>(source_.schedulingGaps()),
        static_cast<unsigned long>(source_.fastRecoveries()));
    Log.printf("[CHARGE SAFETY] %s (diagnostic only; BMS controls charge)\n",coldChargeStatus(snapshot_,now));
    Log.printf("[CHIP TEMP] now=%.2f first=%.2f coldRecovery=%u\n",
        snapshot_.boardTempFresh?snapshot_.boardTempC:NAN,
        snapshot_.boardBootTempValid?snapshot_.boardBootTempC:NAN,coldRecovery(snapshot_,now));
    Log.printf("[CLIMATE] dew=%.2f margin=%.2f risk=%s\n",snapshot_.dewPointC,snapshot_.condensationMarginC,snapshot_.condensationRisk);
    Log.printf("[SAFETY] demand=%u coreMin=%.2f profile=%u enabled=%u reserve=%u battery=%u\n",p.preheatDemand,p.bmsMinimumC,snapshot_.battery.profileVerified,snapshot_.heatingEnabled,p.reserve,p.onBattery);
    Log.printf("[ZONES] LEFT=%s RIGHT=%s BOTTOM=%s\n",heatBlockName(p.zone[0]),heatBlockName(p.zone[1]),heatBlockName(p.zone[2]));
    Log.printf("[PWM] GPIO5=%u GPIO6=%u GPIO7=%u driver=%u leaseExpirations=%lu\n",heaterOutputs_.applied(0),heaterOutputs_.applied(1),heaterOutputs_.applied(2),heaterOutputs_.ready(),static_cast<unsigned long>(heaterOutputs_.deadlineExpirations()));
    Log.printf("[HEAT MODE] mode=%s request=%u reserve=%u battery=%u\n",
                  heatModeName(p.mode),p.request.enabled,p.reserve,p.onBattery);
    Log.printf("[HEAT REQUEST] requested=%u duty=%u reason=%s; OUTPUT_PERMIT=%u\n",
               p.request.enabled,p.request.duty,requestReasonName(p.request.reason),p.allowed);
    Log.printf("[MANUAL] active=%u remaining=%lu s reason=%s lastStop=%s cellMin=%.3f cellMax=%.3f limits=%u\n",p.manualMode,
                  static_cast<unsigned long>((snapshot_.manualHeat.remainingMs(now)+999u)/1000u),
                  heatBlockName(p.reason),snapshot_.manualStopReason,
                  snapshot_.battery.frameFresh?snapshot_.battery.cellMinV:NAN,
                  snapshot_.battery.frameFresh?snapshot_.battery.cellMaxV:NAN,snapshot_.battery.cellVoltageLimitsValid);
    Log.printf("[SAFETY] heater=%s reason=%s\n",
                  p.allowed ? "PERMITTED" : (p.reason == HeatBlock::None ? "STANDBY" : "BLOCKED"),
                  heatBlockName(p.reason));
    if (p.criticalLatched) Log.printf("[FAULT] LATCHED reason=%s stable=%lu ms\n",
        heatBlockName(p.latchedReason), static_cast<unsigned long>(p.faultStableMs));
}
}
