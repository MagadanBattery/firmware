#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace Magadan {
// Fixed DS1..DS4 ROM slots on GPIO4, independent of discovery order.
constexpr uint8_t expectedProbeRoms[4][8] = {
        {0x28,0xB1,0x50,0x0D,0,3,0x24,0x31},
        {0x28,0x25,0x77,0x0D,0,3,0x24,0xF5},
        {0x28,0x73,0x4C,0x0D,0,3,0x24,0x9D},
        {0x28,0x3F,0x82,0x0D,0,3,0x24,0x15}};
struct TemperatureSet {
    float bms[4] = {NAN, NAN, NAN, NAN};
    float probes[4] = {NAN, NAN, NAN, NAN}; // DS1 right, DS2 left, DS3 electronics, DS4 bottom
    // Diagnostics only: sensor words in BMS wire order; never a heat permit.
    int16_t bmsRaw[4] = {INT16_MIN,INT16_MIN,INT16_MIN,INT16_MIN};
    uint8_t absentMask = 0xff;
    bool bmsFresh = false;
    bool probesFresh = false;
    bool probeRomsVerified = false;
    uint8_t detectedProbeCount = 0;
    uint8_t probeRoms[4][8] = {};
    bool probeRomValid[4] = {false, false, false, false};
    uint32_t probeSequence[4] = {};
    uint32_t bmsAgeMs = UINT32_MAX;
    uint32_t probesAgeMs = UINT32_MAX;
    bool matchesRom(unsigned i) const {
        return i < 4 && probeRomValid[i] &&
            memcmp(probeRoms[i], expectedProbeRoms[i], sizeof(probeRoms[i])) == 0;
    }
};
struct BatteryState {
    bool boundDevice = false;
    bool bleConnected = false;
    bool mosValid = false;
    int8_t chargerFlag = -1;
    float mosC = NAN;
    float mosTripC = NAN;
    float mosRecoveryC = NAN;
    float capacityPct = NAN;
    float packVoltage = NAN;
    float currentA = NAN;
    float soc = NAN;
    float cellMinV = NAN;
    float cellMaxV = NAN;
    float cellUvpV = NAN;
    float cellOvpV = NAN;
    bool cellVoltageLimitsValid = false;
    uint8_t cellCount = 0;
    bool connected = false;
    bool frameFresh = false;
    bool baseProfileVerified = false;
    bool cellLimitsApproved = false;
    bool profileVerified = false;  // Aggregate for diagnostics only.
    const char* profileWarning = nullptr;
    bool chargeMosOn = false;
    bool dischargeMosOn = false;
    uint32_t frameAgeMs = UINT32_MAX;
    uint32_t checksumErrors = 0, invalidFrames = 0;
};
struct InaState {
    float volts[3] = {NAN, NAN, NAN};
    bool fresh = false;
    uint32_t sampledMs = 0;
};
enum class SourceState : uint8_t { Unknown, Absent, Present, Confirming, Fault };
// Logical 8-bit PWM: 255 means full ON; the LEDC timer has 256 ticks.
constexpr unsigned pwmHardwareTicks(uint8_t duty){return duty==255?256u:unsigned(duty);}
constexpr unsigned pwmDutyForPercent(unsigned pct){return pct>=100?255u:(pct*256u+50u)/100u;}
// Preserve the previous low-power ceiling for AUTO battery heating,
// charge-preheat cutback and transient measurement grace.
constexpr uint8_t kLowPowerHeatDuty=64;
// RAM-only, wrap-safe timer. A restart can never resume a manual cycle.
struct ManualHeatTimer {
    static constexpr uint8_t minMinutes=10, maxMinutes=60, maxDuty=255, defaultPower=25;
    uint32_t startedMs=0, durationMs=0;
    uint8_t powerPct=defaultPower; // absolute PWM percent
    uint32_t remainingMs(uint32_t now) const {
        const uint32_t elapsed=now-startedMs;
        return durationMs && elapsed<durationMs ? durationMs-elapsed : 0;
    }
    bool active(uint32_t now) const { return remainingMs(now)!=0; }
    unsigned requestedDuty() const {
        return pwmDutyForPercent(powerPct);
    }
    bool start(uint32_t now,unsigned minutes,unsigned power=defaultPower) {
        if(minutes<minMinutes || minutes>maxMinutes || power>100 || active(now))return false;
        powerPct=uint8_t(power);startedMs=now;durationMs=minutes*60000u;return true;
    }
    bool adjust(uint32_t now,unsigned power) {
        if(!active(now)||power>100)return false;
        powerPct=uint8_t(power);return true;
    }
    void cancel(){durationMs=0;}
};
struct SystemSnapshot {
    TemperatureSet temperatures;
    BatteryState battery;
    InaState ina;
    // Automatic mode request, never a hardware permit. Manual heat is separate.
    bool heatingEnabled = true;
    ManualHeatTimer manualHeat;
    const char* manualStopReason="NONE";
    bool faultResetRequested = false;
    bool faultStorageReady = true;
    bool driverReady = false;
    SourceState externalSource = SourceState::Unknown;
    bool boardTempFresh=false, boardBootTempValid=false;
    float boardTempC=NAN, boardBootTempC=NAN;
    uint32_t boardTempSampleMs=0;
    bool environmentFresh = false;
    uint32_t environmentSampleMs = 0;
    float environmentC = NAN;
    float environmentTemp = NAN;
    float humidityPct = NAN;
    float dewPointC = NAN;
    float minimumSurfaceC = NAN;
    float condensationMarginC = NAN;
    const char* condensationRisk = "UNKNOWN";
    bool otaInProgress = false;
    bool resetLock = false;
};
// Cold recovery is a diagnostic classification, not a heater permit.
// No inference from missing measurements alone.
inline bool coldRecovery(const SystemSnapshot& s, uint32_t now) {
    const bool coldAir=s.environmentFresh && isfinite(s.environmentTemp) && s.environmentTemp<=-20.0f;
    const bool coldChip=s.boardTempFresh && now-s.boardTempSampleMs<=5000u &&
        isfinite(s.boardTempC) && s.boardTempC<=-20.0f;
    return (coldAir || coldChip) &&
        (!s.battery.frameFresh || !s.temperatures.bmsFresh ||
         !s.ina.fresh || now-s.ina.sampledMs>1250u);
}
// Diagnostics only: actual charge interruption is the responsibility of the BMS
// or an independent, fail-safe charge disconnect. No inferred temperature permits charging.
inline const char* coldChargeStatus(const SystemSnapshot& s,uint32_t now) {
    const auto& b=s.battery;const auto& t=s.temperatures;
    const bool frame=b.frameFresh&&b.frameAgeMs<=2500;
    const bool current=frame&&isfinite(b.currentA);
    bool cold=false,complete=frame&&t.bmsFresh&&t.bmsAgeMs<=2500;
    if(frame&&t.bmsAgeMs<=2500){
        for(unsigned i=0;i<4;i++){
            const float v=t.bms[i];
            if((t.absentMask&(1u<<i))||!isfinite(v)||v<-40.0f||v>100.0f){
                complete=false;continue;
            }
            if(v<=0.0f)cold=true;
        }
    }
    const bool charging=current&&b.currentA>0.20f;
    if(cold&&charging)return "COLD_CHARGING";
    if(cold&&frame&&b.mosValid&&b.chargeMosOn)return "COLD_CHARGE_MOS_ON";
    if(cold&&current&&b.mosValid&&!b.chargeMosOn)return "COLD_MOS_OFF";
    if(cold)return "COLD_CHARGE_UNKNOWN";
    if(!complete&&charging)return "CHARGING_TEMP_UNKNOWN";
    const bool coldAir=s.environmentFresh&&isfinite(s.environmentTemp)&&s.environmentTemp<=0.0f;
    const bool coldChip=s.boardTempFresh&&now-s.boardTempSampleMs<=5000u&&isfinite(s.boardTempC)&&s.boardTempC<=0.0f;
    if(!complete&&(coldAir||coldChip))return "COLD_CHARGE_UNKNOWN";
    if(!complete||!current||!b.mosValid)return "UNKNOWN";
    return "NO_COLD_CHARGE_DETECTED";
}

}


