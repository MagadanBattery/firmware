#ifndef BMS_MANAGER_H
#define BMS_MANAGER_H

#include <Arduino.h>
#include <NimBLEDevice.h>

// BLE connection and telemetry.
bool bms_init(String targetMac);
void bms_update(void (*pollIo)()=nullptr);
float bms_getVoltage();
float bms_getTemperature();
float bms_getTemperature2();
float bms_getTemperature3();
float bms_getTemperature4();
int16_t bms_getRawTemperature(uint8_t index);
uint8_t bms_getTemperatureAbsentMask();
uint32_t bms_checksumErrorCount();
uint32_t bms_invalidFrameCount();
uint32_t bms_getLastFrameAgeMs();
bool bms_isConnected();
bool bms_linkUp();
int8_t bms_chargerFlag();
float bms_capacityPct();
uint8_t bms_getCellCount();
float bms_getCellVoltage(uint8_t index);
bool bms_hasCellData();
bool bms_cellVoltageProtectionLimits(float& uvp, float& ovp);
float bms_getCurrent();
float bms_remainingAh();
uint8_t bms_getSOC();

// Settings API used by the MagadanBattery web interface.
bool bms_requestSettings();
bool bms_hasSettings();
String bms_getSettingsJson();
bool bms_writeSetting(uint8_t registerId, float value, const String& settingsPassword, String& error);
String bms_getWriteStatusJson();

#include <ArduinoJson.h>
void bms_diagnostics(JsonObject obj);
float bms_mosTemperature();
int8_t bms_chargeMos();
int8_t bms_dischargeMos();
bool bms_mosLimits(float& trip, float& recovery);
bool bms_baseProfileVerified();
bool bms_cellLimitsApproved();
bool bms_profileReady();
const char* bms_profileWarning();

bool bms_serviceSet(bool);
bool bms_serviceActive();
uint32_t bms_serviceSeconds();
uint32_t bms_drops();

#endif
