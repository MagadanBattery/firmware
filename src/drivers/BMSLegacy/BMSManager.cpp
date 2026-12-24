#include "ChargeProfile.h"
#include "BMSManager.h"
#include "DualLogger.h"
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <ArduinoJson.h>

static NimBLEClient* pClient = nullptr;
static NimBLERemoteCharacteristic* pNotifyChar = nullptr;
static NimBLERemoteCharacteristic* pWriteChar = nullptr;
static bool writeWithResponse = false;
static bool doConnect = false;
static NimBLEAddress* pServerAddress = nullptr;
static bool connected = false;
static bool activated = false;

static float currentVoltage = 0.0f;
static float currentTemps[4] = {NAN,NAN,NAN,NAN};
static int16_t currentRawTemps[4] = {0, 0, 0, 0};
static uint8_t currentTempAbsentMask = 0xFF;
static float currentAmps = 0.0f;
static uint32_t remainingMah,fullMah,cycles,cycleMah;
static uint8_t reportedSoh,chargerFlag;
static String hw,sw;
static uint8_t currentSoc = 0;
static uint8_t configuredCellCount = 0;
static uint8_t currentCellCount = 0;
static float cellVoltages[32] = {0.0f};
static bool cellDataValid = false;
static String targetBmsMac = "";

static uint8_t settingsFrame[300] = {0};
static bool settingsFrameValid = false;
static uint32_t settingsReceivedMs = 0;
static uint32_t settingsRevision = 0;
static uint32_t lastSettingsRequestMs = 0;

static bool deviceInfoFrameValid = false;
static uint8_t supportedCommands[32] = {0};


// JK BLE notifications mix ASCII AT\r\n, 20-byte ACKs and 300-byte data frames.
static uint8_t rxBuffer[1024];
static size_t rxLen = 0;
static uint8_t cmdCounter = 0;

static uint32_t frameTime;
static uint32_t lastNotifyMs = 0;
static bool freshTelemetry = false; // True only after a valid JK telemetry frame is decoded.
static const uint32_t BMS_TIMEOUT_MS = 5000;
static const uint32_t BMS_RECONNECT_MS = 15000;

static const uint8_t JK_DATA_PREAMBLE[4] = {0x55, 0xAA, 0xEB, 0x90};
static const uint8_t JK_CMD_PREAMBLE[4]  = {0xAA, 0x55, 0x90, 0xEB};
static const NimBLEUUID JK_SERVICE_UUID("0000ffe0-0000-1000-8000-00805f9b34fb");
static const NimBLEUUID JK_CHAR_UUID("0000ffe1-0000-1000-8000-00805f9b34fb");

static float mosTemperature=NAN;
static int8_t chargeMos=-1, dischargeMos=-1;
static uint32_t badChecksum, invalidFrames;
static uint8_t activationStep;
static uint32_t activationAt;

struct SettingDef {
    uint8_t reg;
    const char* label;
    const char* group;
    const char* unit;
    uint16_t offset;
    uint8_t length;
    float scale;       // displayed = raw * scale
    bool isSigned;
    bool isBool;
    int8_t bit;        // -1 for a normal field; otherwise bit in controls mask at bytes 282..283
    float minValue;
    float maxValue;
    uint8_t decimals;
};

// Register IDs, offsets and scaling follow the JK02_32S settings frame map.
// This list intentionally excludes factory reset, calibration and destructive service actions.
static const SettingDef SETTING_DEFS[] = {
    {0x01, "Напряжение автоматического перехода в спящий режим", "Энергосбережение", "В", 6, 4, 0.001f, false, false, -1, 0.0f, 5.0f, 3},
    {0x02, "Защита ячейки от переразряда (UVP)", "Защита напряжения", "В", 10, 4, 0.001f, false, false, -1, 0.5f, 5.0f, 3},
    {0x03, "Восстановление после UVP (UVPR)", "Защита напряжения", "В", 14, 4, 0.001f, false, false, -1, 0.5f, 5.0f, 3},
    {0x04, "Защита ячейки от перенапряжения (OVP)", "Защита напряжения", "В", 18, 4, 0.001f, false, false, -1, 0.5f, 5.0f, 3},
    {0x05, "Восстановление после OVP (OVPR)", "Защита напряжения", "В", 22, 4, 0.001f, false, false, -1, 0.5f, 5.0f, 3},
    {0x06, "Порог разницы для балансировки", "Балансировка", "В", 26, 4, 0.001f, false, false, -1, 0.0f, 1.0f, 3},
    {0x07, "Напряжение при SOC 100 %", "Расчёт заряда", "В", 30, 4, 0.001f, false, false, -1, 0.0f, 5.0f, 3},
    {0x08, "Напряжение при SOC 0 %", "Расчёт заряда", "В", 34, 4, 0.001f, false, false, -1, 0.0f, 5.0f, 3},
    {0x09, "Заданное напряжение заряда (RCV)", "Заряд", "В", 38, 4, 0.001f, false, false, -1, 0.0f, 5.0f, 3},
    {0x0A, "Поддерживающее напряжение (RFV)", "Заряд", "В", 42, 4, 0.001f, false, false, -1, 0.0f, 5.0f, 3},
    {0x0B, "Напряжение отключения батареи", "Защита напряжения", "В", 46, 4, 0.001f, false, false, -1, 0.0f, 60.0f, 3},
    {0x0C, "Максимальный ток заряда", "Токовая защита", "А", 50, 4, 0.001f, false, false, -1, 0.0f, 1000.0f, 2},
    {0x0D, "Задержка защиты от сверхтока заряда", "Токовая защита", "с", 54, 4, 1.0f, false, false, -1, 0.0f, 3600.0f, 0},
    {0x0E, "Время восстановления после сверхтока заряда", "Токовая защита", "с", 58, 4, 1.0f, false, false, -1, 0.0f, 3600.0f, 0},
    {0x0F, "Максимальный ток разряда", "Токовая защита", "А", 62, 4, 0.001f, false, false, -1, 0.0f, 1000.0f, 2},
    {0x10, "Задержка защиты от сверхтока разряда", "Токовая защита", "с", 66, 4, 1.0f, false, false, -1, 0.0f, 3600.0f, 0},
    {0x11, "Время восстановления после сверхтока разряда", "Токовая защита", "с", 70, 4, 1.0f, false, false, -1, 0.0f, 3600.0f, 0},
    {0x12, "Время восстановления после КЗ", "Токовая защита", "с", 74, 4, 1.0f, false, false, -1, 0.0f, 3600.0f, 0},
    {0x13, "Максимальный ток балансировки", "Балансировка", "А", 78, 4, 0.001f, false, false, -1, 0.0f, 100.0f, 3},
    {0x14, "Перегрев при заряде (OTP)", "Температурная защита", "°C", 82, 4, 0.1f, false, false, -1, -40.0f, 150.0f, 1},
    {0x15, "Возврат после перегрева при зарядке", "Температурная защита", "°C", 86, 4, 0.1f, false, false, -1, -40.0f, 150.0f, 1},
    {0x16, "Перегрев при разряде (OTP)", "Температурная защита", "°C", 90, 4, 0.1f, false, false, -1, -40.0f, 150.0f, 1},
    {0x17, "Восстановление температуры разряда", "Температурная защита", "°C", 94, 4, 0.1f, false, false, -1, -40.0f, 150.0f, 1},
    {0x18, "Низкая температура заряда (UTP)", "Температурная защита", "°C", 98, 4, 0.1f, true, false, -1, -80.0f, 80.0f, 1},
    {0x19, "Возврат после охлаждения при зарядке", "Температурная защита", "°C", 102, 4, 0.1f, true, false, -1, -80.0f, 80.0f, 1},
    {0x1A, "Перегрев силовых ключей", "Температурная защита", "°C", 106, 4, 0.1f, true, false, -1, -40.0f, 150.0f, 1},
    {0x1B, "Восстановление температуры силовых ключей", "Температурная защита", "°C", 110, 4, 0.1f, true, false, -1, -40.0f, 150.0f, 1},
    {0x1C, "Количество ячеек в сборке", "Параметры батареи", "шт.", 114, 1, 1.0f, false, false, -1, 3.0f, 8.0f, 0},
    {0x1D, "Заряд разрешён", "Переключатели", "", 118, 1, 1.0f, false, true, -1, 0.0f, 1.0f, 0},
    {0x1E, "Разряд разрешён", "Переключатели", "", 122, 1, 1.0f, false, true, -1, 0.0f, 1.0f, 0},
    {0x1F, "Балансировка включена", "Переключатели", "", 126, 1, 1.0f, false, true, -1, 0.0f, 1.0f, 0},
    {0x20, "Ёмкость батареи", "Параметры батареи", "А·ч", 130, 4, 0.001f, false, false, -1, 0.0f, 10000.0f, 2},
    {0x21, "Задержка защиты от КЗ", "Токовая защита", "мкс", 134, 4, 1.0f, false, false, -1, 0.0f, 1000000.0f, 0},
    {0x22, "Напряжение начала балансировки", "Балансировка", "В", 138, 4, 0.001f, false, false, -1, 0.0f, 5.0f, 3},
    {0x25, "Время предварительного заряда", "Заряд", "с", 274, 4, 1.0f, false, false, -1, 0.0f, 3600.0f, 0},
    {0x27, "Подогрев BMS", "Дополнительные функции", "", 282, 2, 1.0f, false, true, 0, 0.0f, 1.0f, 0},
    {0x28, "Датчики температуры BMS отключены", "Дополнительные функции", "", 282, 2, 1.0f, false, true, 1, 0.0f, 1.0f, 0},
    {0x29, "Контроль связи с GPS", "Дополнительные функции", "", 282, 2, 1.0f, false, true, 2, 0.0f, 1.0f, 0},
    {0x2A, "Режим порта (вкл. = RS485, выкл. = CAN)", "Связь", "", 282, 2, 1.0f, false, true, 3, 0.0f, 1.0f, 0},
    {0x2B, "Дисплей всегда включён", "Дополнительные функции", "", 282, 2, 1.0f, false, true, 4, 0.0f, 1.0f, 0},
    {0x2C, "Специальное зарядное устройство", "Заряд", "", 282, 2, 1.0f, false, true, 5, 0.0f, 1.0f, 0},
    {0x2D, "Автоматический переход в спящий режим", "Энергосбережение", "", 282, 2, 1.0f, false, true, 6, 0.0f, 1.0f, 0},
    {0x2E, "Функция PCL отключена", "Дополнительные функции", "", 282, 2, 1.0f, false, true, 7, 0.0f, 1.0f, 0},
    {0x2F, "Сохранение данных по таймеру", "Дополнительные функции", "", 282, 2, 1.0f, false, true, 8, 0.0f, 1.0f, 0},
    {0x30, "Режим поддерживающего заряда", "Заряд", "", 282, 2, 1.0f, false, true, 9, 0.0f, 1.0f, 0},
    {0x37, "Температура включения подогрева", "Подогрев", "°C", 284, 1, 1.0f, true, false, -1, -50.0f, 100.0f, 0},
    {0x38, "Температура отключения подогрева", "Подогрев", "°C", 285, 1, 1.0f, true, false, -1, -50.0f, 100.0f, 0},
    {0x39, "Задержка автоматического перехода в спящий режим", "Энергосбережение", "ч", 286, 1, 1.0f, false, false, -1, 0.0f, 255.0f, 0},
    {0x3A, "Низкая температура разряда", "Температурная защита", "°C", 296, 1, 1.0f, true, false, -1, -80.0f, 80.0f, 0},
    {0x3B, "Восстановление температуры разряда", "Температурная защита", "°C", 297, 1, 1.0f, true, false, -1, -80.0f, 80.0f, 0}
};
static const size_t SETTING_COUNT = sizeof(SETTING_DEFS) / sizeof(SETTING_DEFS[0]);

// ---------- CRC: 8-bit sum ----------
static uint8_t jkCRC(const uint8_t* data, size_t len) {
    uint8_t sum = 0;
    for (size_t i = 0; i < len; i++) sum = static_cast<uint8_t>(sum + data[i]);
    return sum;
}

static bool hasPrefix(const uint8_t* data, const uint8_t* prefix) {
    return data[0] == prefix[0] && data[1] == prefix[1] && data[2] == prefix[2] && data[3] == prefix[3];
}

static void removeRxBytes(size_t count) {
    if (count >= rxLen) { rxLen = 0; return; }
    memmove(rxBuffer, rxBuffer + count, rxLen - count);
    rxLen -= count;
}

static uint16_t readU16LE(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}
static uint32_t readU32LE(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}
static int32_t readI32LE(const uint8_t* p) { return static_cast<int32_t>(readU32LE(p)); }
static int16_t readI16LE(const uint8_t* p) { return static_cast<int16_t>(readU16LE(p)); }
static uint8_t countBits32(uint32_t value) {
    uint8_t count = 0;
    while (value != 0) { count += static_cast<uint8_t>(value & 1U); value >>= 1; }
    return count;
}
static String readNullTerminated(const uint8_t* data, size_t length) {
    char text[65] = {0};
    const size_t n = (length < sizeof(text) - 1) ? length : sizeof(text) - 1;
    memcpy(text, data, n);
    text[n] = '\0';
    return String(text);
}
static bool isCommandSupported(uint8_t command) {
    if (!deviceInfoFrameValid) return false;
    return (supportedCommands[command / 8] & (1U << (command % 8))) != 0;
}
static const SettingDef* findSetting(uint8_t reg) {
    for (size_t i = 0; i < SETTING_COUNT; i++) if (SETTING_DEFS[i].reg == reg) return &SETTING_DEFS[i];
    return nullptr;
}
static uint32_t getRawSetting(uint8_t reg) {
    const SettingDef* def = findSetting(reg);
    if (!def || !settingsFrameValid) return 0;
    if (def->isBool && def->bit >= 0) {
        const uint16_t controls = readU16LE(settingsFrame + 282);
        return (controls >> def->bit) & 1U;
    }
    if (def->length == 1) return settingsFrame[def->offset];
    if (def->length == 2) return readU16LE(settingsFrame + def->offset);
    return readU32LE(settingsFrame + def->offset);
}
static float getDisplaySetting(const SettingDef& def) {
    uint32_t raw = getRawSetting(def.reg);
    if (def.isSigned) {
        int32_t signedRaw = (def.length == 1) ? static_cast<int8_t>(raw) :
                            (def.length == 2) ? static_cast<int16_t>(raw) : static_cast<int32_t>(raw);
        return static_cast<float>(signedRaw) * def.scale;
    }
    return static_cast<float>(raw) * def.scale;
}

// ---------- Device info frame ----------
static void parseJK02DeviceInfoFrame(const uint8_t* data, size_t len) {
    if (len != 300 || data[4] != 0x03 || data[299] != jkCRC(data, 299)) return;

    deviceInfoFrameValid = true;
    memcpy(supportedCommands, data + 150, sizeof(supportedCommands));
    String vendor = readNullTerminated(data + 6, 16);
    String hardware = readNullTerminated(data + 22, 8);
    String software = readNullTerminated(data + 30, 8);
    Log.printf("[BMS] Device info received (HW=%s, SW=%s); supported settings mask loaded\n",
                  hardware.c_str(), software.c_str());
    hw=hardware;sw=software;
    Log.printf("[Compatibility] Controller: %.16s\n",vendor.c_str());
    (void)vendor; // Manufacturer details remain in internal diagnostics only.
}

// ---------- Settings frame ----------
static void parseJK02SettingsFrame(const uint8_t* data, size_t len) {
    if (len != 300 || data[4] != 0x01 || data[299] != jkCRC(data, 299)) return;
    memcpy(settingsFrame, data, 300);
    settingsFrameValid = true;
    settingsReceivedMs = frameTime;
    settingsRevision++;
    const uint32_t count=readU32LE(data+114);
    if(!count || count>32){settingsFrameValid=false;freshTelemetry=false;return;}
    configuredCellCount=count;
    Log.printf("[BMS] Settings frame decoded; configured cell count=%u\n", configuredCellCount);

    Log.printf("[BMS] settings rev=%lu raw98=%ld raw102=%ld OTP=%.1f hotRecovery=%.1f\n",
               settingsRevision,readI32LE(data+98),readI32LE(data+102),
               readI32LE(data+82)*0.1f,readI32LE(data+86)*0.1f);
    Log.printf("[BMS] UTP=%.1f recovery=%.1f OVP=%.3f capacity=%.1f Ah\n",
               readI32LE(data+98)*0.1f, readI32LE(data+102)*0.1f,
               readU32LE(data+18)*0.001f, readU32LE(data+130)*0.001f);
}

// ---------- Cell/status frame ----------
static void parseJK02Frame(const uint8_t* data, size_t len) {
    if (len != 300 || data[4] != 0x02) return;
    if (data[299] != jkCRC(data, 299)) { Log.println("[BMS] JK frame 0x02: CRC error"); return; }

    const uint32_t rawV = readU32LE(data + 150);
    const float voltage = rawV * 0.001f;
    if (voltage < 8.0f || voltage > 60.0f) {
        freshTelemetry=false;cellDataValid=false;
        Log.printf("[BMS] JK frame CRC OK, but pack voltage %.3f V is out of expected range\n", voltage);
        return;
    }

    const uint32_t activeMask = readU32LE(data + 70);
    const uint8_t maskCellCount = countBits32(activeMask);
    uint8_t cellCount = configuredCellCount;
    if (cellCount == 0 && maskCellCount > 0) cellCount = maskCellCount;
    if (cellCount > 32) cellCount = 0;

    if(data[173]>100 || cellCount!=4 || activeMask!=15){
        freshTelemetry=false; cellDataValid=false; return;
    }
    currentCellCount = cellCount;
    bool cellsOk = (cellCount > 0);
    float cellSum = 0.0f;
    for (uint8_t i = 0; i < 32; i++) {
        cellVoltages[i] = 0.0f;
        if (i >= cellCount) continue;
        const uint16_t rawCell = readU16LE(data + 6 + (static_cast<size_t>(i) * 2));
        const float cellV = rawCell * 0.001f;
        cellVoltages[i] = cellV;
        if (cellV < 0.5f || cellV > 5.0f) cellsOk = false;
        cellSum += cellV;
    }

    const int32_t rawCurrent = readI32LE(data + 158);
    const float amps = rawCurrent * 0.001f;
    // Temperature map and values were confirmed by the user against the live JK BMS.
    // Each field is a signed little-endian 16-bit value in 0.1 degC units.
    // Confirmed order: T1=162, T2=164, T3=258, T4=256.
    // Byte 214 is kept as a raw diagnostic byte only; it is not treated as an
    // absent-sensor mask for this confirmed frame map.
    float decodedTemps[4] = {NAN,NAN,NAN,NAN};
    const uint16_t tempOffsets[4] = {162, 164, 258, 256};
    uint8_t absentSensorMask = 0;

    for (uint8_t i = 0; i < 4; ++i) {
        const int16_t raw = readI16LE(data + tempOffsets[i]);
        const float tempC = static_cast<float>(raw) * 0.1f;
        currentRawTemps[i] = raw;

        // JK invalid/disconnected probe marker: -2000 in 0.1 degC units.
        const bool valid = (raw != -2000) && (tempC >= -40.0f) && (tempC <= 120.0f);
        if (valid) {
            decodedTemps[i] = tempC;
        } else {
            absentSensorMask |= static_cast<uint8_t>(1U << i);
        }

    }

    if(!cellsOk || fabsf(cellSum-voltage)>0.5f || fabsf(amps)>1000.0f){
        freshTelemetry=false; cellDataValid=false; return;
    }
    // JK02_32S, status frame. Values describe JK reports, not a physical feedback circuit.
    const int16_t mosRaw=readI16LE(data+144); // JK02_32S, tenths C
    mosTemperature=mosRaw>=-400 && mosRaw<=1200 && mosRaw!=850 ? mosRaw*0.1f : NAN;
    chargeMos=data[198]<=1 ? int8_t(data[198]) : -1;
    dischargeMos=data[199]<=1 ? int8_t(data[199]) : -1;
    currentVoltage = voltage;
    currentAmps = amps;
    currentSoc = data[173];
    remainingMah=readU32LE(data+174);
    fullMah=readU32LE(data+178);
    cycles=readU32LE(data+182);
    // JK02_32S map. Advisory fields only, never a charge or heat permit.
    cycleMah=readU32LE(data+186);
    reportedSoh=data[190];
    chargerFlag=data[245];
    static uint32_t lastTemperatureDiagnosticMs=0;
    if (millis()-lastTemperatureDiagnosticMs>=5000 || !lastTemperatureDiagnosticMs) {
        lastTemperatureDiagnosticMs=millis();
        Log.printf("[BMS TEMPERATURES] MOS=%.1fC T1=%.1fC(raw=%d) T2=%.1fC(raw=%d) T3=%.1fC(raw=%d) T4=%.1fC(raw=%d) invalidMask=0x%02X\n",
                   mosTemperature,
                   decodedTemps[0], static_cast<int>(currentRawTemps[0]),
                   decodedTemps[1], static_cast<int>(currentRawTemps[1]),
                   decodedTemps[2], static_cast<int>(currentRawTemps[2]),
                   decodedTemps[3], static_cast<int>(currentRawTemps[3]),
                   absentSensorMask);
    }
    for (uint8_t i = 0; i < 4; ++i) currentTemps[i] = decodedTemps[i];
    currentTempAbsentMask = absentSensorMask;
    cellDataValid = cellsOk;
    lastNotifyMs = frameTime;
    freshTelemetry = true;

    static uint32_t lastLog;
    if(!lastLog || millis()-lastLog>=15000){
        lastLog=millis();
        Log.printf("[BMS] %.3f V %+.3f A SOC=%u%% charge=%d discharge=%d invalidT=0x%02X\n",
                   currentVoltage,currentAmps,currentSoc,chargeMos,dischargeMos,currentTempAbsentMask);
    }
}

// ---------- Mixed JK BLE stream parser ----------
static void processRxBuffer() {
    while (rxLen >= 4) {
        size_t preamblePos = rxLen;
        bool isDataFrame = false;
        for (size_t i = 0; i + 3 < rxLen; i++) {
            if (hasPrefix(rxBuffer + i, JK_DATA_PREAMBLE)) { preamblePos = i; isDataFrame = true; break; }
            if (hasPrefix(rxBuffer + i, JK_CMD_PREAMBLE)) { preamblePos = i; isDataFrame = false; break; }
        }
        if (preamblePos == rxLen) {
            const size_t keep = (rxLen < 3) ? rxLen : 3;
            if (keep > 0) memmove(rxBuffer, rxBuffer + rxLen - keep, keep);
            rxLen = keep;
            return;
        }
        if (preamblePos > 0) removeRxBytes(preamblePos);

        if (isDataFrame) {
            if (rxLen < 300) return;
            const uint8_t frameType = rxBuffer[4];
            const bool crcOk = (rxBuffer[299] == jkCRC(rxBuffer, 299));
            if (crcOk) {
                if (frameType == 0x01) parseJK02SettingsFrame(rxBuffer, 300);
                else if (frameType == 0x02) {parseJK02Frame(rxBuffer, 300); if(!freshTelemetry) ++invalidFrames;}
                else if (frameType == 0x03) parseJK02DeviceInfoFrame(rxBuffer, 300);
            } else {
                if (frameType == 0x02)
                    Log.println("[BMS] Telemetry frame CRC error");
                ++badChecksum; freshTelemetry=false; cellDataValid=false;
                if(frameType==1) settingsFrameValid=false;
                Log.printf("[BMS] RX data frame type=0x%02X, CRC=ERROR\n", frameType);
            }
            removeRxBytes(crcOk ? 300 : 1);
        } else {
            if (rxLen < 20) return;
            const bool crcOk = (rxBuffer[19] == jkCRC(rxBuffer, 19));
            if (crcOk && rxBuffer[4] == 0xC8 && rxBuffer[5] == 0x01) {
                const uint8_t status = rxBuffer[6];
                Log.printf("[BMS] Command ACK: status=0x%02X\n", status);
            } else if (crcOk) {
                Log.printf("[BMS] RX 20-byte JK frame: type=0x%02X, CRC=OK\n", rxBuffer[4]);
            } else {++badChecksum;freshTelemetry=cellDataValid=false;Log.println("[BMS] RX 20-byte JK frame: CRC=ERROR");}
            removeRxBytes(crcOk ? 20 : 1);
        }
    }
}

struct BleChunk { uint32_t at; uint16_t size; uint8_t bytes[64]; };
static QueueHandle_t inbox;
static uint32_t serviceStart;
static bool service;
struct Discovery {
    NimBLERemoteCharacteristic* rx;
    NimBLERemoteCharacteristic* tx;
    bool response;
};
static QueueHandle_t discoveryResult;
static bool discovering=false;
static uint32_t discoveryStarted=0;
static bool discoveryCancelled=false;
static uint32_t drops;
bool bms_serviceActive(){return service;}
uint32_t bms_serviceSeconds(){return service ? 600-min(600UL,(millis()-serviceStart)/1000U) : 0;}
uint32_t bms_drops(){return __atomic_load_n(&drops,__ATOMIC_RELAXED);}
bool bms_serviceSet(bool on){
    if (!pServerAddress || !inbox || discovering) return false;
    service=on; serviceStart=millis(); activationStep=0; configuredCellCount=0;
    connected=activated=freshTelemetry=settingsFrameValid=deviceInfoFrameValid=cellDataValid=false;
    rxLen=0; pNotifyChar=nullptr; pWriteChar=nullptr;
    doConnect=!on;
    if(pClient && pClient->isConnected()) pClient->disconnect();
    xQueueReset(inbox);
    Log.println(on?"[Service] BLE paused":"[Service] BLE reconnect requested");
    return true;
}
static void notifyCallback(NimBLERemoteCharacteristic* pChar, uint8_t* pData, size_t length, bool isNotify) {
    (void)pChar; (void)isNotify;
    BleChunk chunk;
    if(!inbox || !length) return;
    chunk.at=millis();
    while(length){
        chunk.size=length>sizeof(chunk.bytes)?sizeof(chunk.bytes):length;
        memcpy(chunk.bytes,pData,chunk.size);
        if(xQueueSend(inbox,&chunk,0)!=pdTRUE){
            __atomic_fetch_add(&drops,1,__ATOMIC_RELAXED);
            break;
        }
        length-=chunk.size;pData+=chunk.size;
    }
}
static void drainInbox(){
    BleChunk chunk;
    static uint32_t previousDrops;
    for(int i=0;i<192 && xQueueReceive(inbox,&chunk,0)==pdTRUE;i++){
        if(previousDrops!=bms_drops()){
            previousDrops=bms_drops(); xQueueReset(inbox); rxLen=0; freshTelemetry=settingsFrameValid=cellDataValid=false; return;
        }
        if(!connected || millis()-chunk.at>2500){rxLen=0;freshTelemetry=cellDataValid=false;continue;}
        if(rxLen && (chunk.at-frameTime>1500 || rxLen+chunk.size>sizeof(rxBuffer))){rxLen=0;freshTelemetry=cellDataValid=false;++invalidFrames;}
        frameTime=chunk.at;
        memcpy(rxBuffer+rxLen,chunk.bytes,chunk.size);rxLen+=chunk.size;
        processRxBuffer();
    }
}

// No general register write primitive. Only zero-length information queries.
static bool sendReadCommand(uint8_t command) {
    if (service || !connected || (command!=0x96 && command!=0x97) || !pWriteChar) return false;
    uint8_t frame[20] = {0xAA, 0x55, 0x90, 0xEB, command, 0};
    frame[16] = cmdCounter++;
    frame[19] = jkCRC(frame, 19);
    const bool ok = pWriteChar->writeValue(frame, sizeof(frame), writeWithResponse);
    Log.printf("[BMS] TX command 0x%02X via FFE1: %s\n", command, ok ? "OK" : "FAILED");
    return ok;
}

// ---------- Init ----------
// A synchronous BLE connection can stall OneWire and INA for seconds.
// GAP and GATT results return through queues. Only loop() parses measurements.
class LinkEvents final : public NimBLEClientCallbacks {
    int result=0;
public:
    void clear(){__atomic_store_n(&result,0,__ATOMIC_RELEASE);}
    int state() const {return __atomic_load_n(&result,__ATOMIC_ACQUIRE);}
    void onConnect(NimBLEClient*) override {__atomic_store_n(&result,1,__ATOMIC_RELEASE);}
    void onConnectFail(NimBLEClient*,int) override {__atomic_store_n(&result,-1,__ATOMIC_RELEASE);}
    void onDisconnect(NimBLEClient*,int) override {__atomic_store_n(&result,-1,__ATOMIC_RELEASE);}
};
static LinkEvents linkEvents;
static bool linking=false;
static uint32_t linkStarted=0;
static bool linkAttempted=false;

bool bms_init(String targetMac) {
    if(!inbox) inbox=xQueueCreate(192,sizeof(BleChunk));
    if(!discoveryResult)discoveryResult=xQueueCreate(1,sizeof(Discovery));
    if(!inbox || !discoveryResult){Log.println("[BMS] BLE queue allocation failed; retry pending");return false;}
    targetBmsMac = targetMac;
    if (pServerAddress) delete pServerAddress;
    pServerAddress = new NimBLEAddress(std::string(targetBmsMac.c_str()), BLE_ADDR_PUBLIC);
    doConnect = true;
    Log.println("[BMS] Saved binding loaded");
    return true;
}

// Service discovery and subscription may wait seconds for the peer.
// Never call Wire or modify the control state on this task.
static void discoverLink(void*){
    Discovery result{};
    auto svc=pClient->getService(JK_SERVICE_UUID);
    if(svc && pClient->isConnected()){
        const auto& chars=svc->getCharacteristics(true);
        for(auto c:chars){
            if(c->getUUID()!=JK_CHAR_UUID)continue;
            if(!result.rx && c->canNotify())result.rx=c;
            if(c->canWriteNoResponse()){result.tx=c;result.response=false;}
            else if(!result.tx && c->canWrite()){result.tx=c;result.response=true;}
        }
        if(!result.rx || !result.tx || !pClient->isConnected() ||
           !result.rx->subscribe(true,notifyCallback,true))result={};
    }
    xQueueSend(discoveryResult,&result,portMAX_DELAY);
    vTaskDelete(nullptr);
}

// ---------- Update ----------
void bms_update(void (*pollIo)()) {
    if(!inbox) return;
    if(discovering){
        Discovery found{};
        if(!xQueueReceive(discoveryResult,&found,0)){
            // Cancel via disconnect, not by deleting the worker while it is
            // inside NimBLE. Driver retains ownership until discovery returns.
            if(!discoveryCancelled && millis()-discoveryStarted>=10000u){
                discoveryCancelled=true;
                Log.println("[BMS] GATT deadline exceeded; disconnect and retry");
                if(pClient && pClient->isConnected())pClient->disconnect();
            }
            return;
        }
        discovering=false;
        if(discoveryCancelled || !found.rx || !found.tx || !pClient->isConnected() || linkEvents.state()!=1){
            if(pClient->isConnected())pClient->disconnect();
            doConnect=true;
            Log.println("[BMS] GATT discovery or subscription failed");
            return;
        }
        pNotifyChar=found.rx;pWriteChar=found.tx;writeWithResponse=found.response;
        connected=true;activated=false;rxLen=0;lastNotifyMs=millis();freshTelemetry=false;
        settingsFrameValid=deviceInfoFrameValid=cellDataValid=false;configuredCellCount=0;
        memset(supportedCommands,0,sizeof supportedCommands);
        activationAt=millis();activationStep=0;
        if(pollIo)pollIo();
        return;
    }
    if(service){
        if(linking && pClient){
            pClient->cancelConnect();
            linking=false;
        }
        if(pClient && pClient->isConnected()) pClient->disconnect();
        if(!bms_serviceSeconds()) bms_serviceSet(false);
        return;
    }
    drainInbox();
    if(connected && pClient && !pClient->isConnected()){bms_serviceSet(false);return;}
    if (connected && millis() - lastNotifyMs > BMS_RECONNECT_MS) {
        Log.println("[BMS] No valid JK data frame for 15 s -> reconnect");
        bms_serviceSet(false);
        return;
    }
    if (connected && !activated && millis()-activationAt>=250) {
        const uint8_t code=activationStep==0 ? 0x97 : 0x96;
        if(!sendReadCommand(code)){ bms_serviceSet(false); return; }
        activationAt=millis();
        if(++activationStep==2){ activated=true; lastSettingsRequestMs=activationAt; }
    }
    if(connected && activated) {
        const uint32_t now=millis();
        const bool dataMissing=!freshTelemetry || now-lastNotifyMs>=BMS_TIMEOUT_MS;
        const uint32_t interval=dataMissing ? 3000u : 30000u;
        if(now-lastSettingsRequestMs>=interval){
            lastSettingsRequestMs=now;
            if(dataMissing)Log.println("[BMS] Telemetry stale; requesting fresh frame");
            if(!sendReadCommand(0x96)) { bms_serviceSet(false); return; }
        }
    }

    if (!doConnect || pServerAddress == nullptr) return;
    if(!linking){
        if(linkAttempted && millis()-linkStarted<3000)return;
        linkStarted=millis();
        linkAttempted=true;
        if(!pClient){
            pClient=NimBLEDevice::createClient();
            if(!pClient)return;
            pClient->setClientCallbacks(&linkEvents,false);
            pClient->setConnectRetries(0);
            pClient->setConnectTimeout(2000);
        }
        if(pClient->isConnected()){
            pClient->disconnect();
            return;
        }
        xQueueReset(inbox);
        pNotifyChar=pWriteChar=nullptr;
        linkEvents.clear();
        linking=pClient->connect(*pServerAddress,true,true);
        if(!linking)Log.println("[BMS] BLE connection request failed");
        return;
    }
    const int event=linkEvents.state();
    if(!event && millis()-linkStarted<4000)return;
    linking=false;
    if(event!=1 || !pClient->isConnected()){
        if(!event)pClient->cancelConnect();
        Log.println("[BMS] BLE connect failed; retry scheduled");
        return;
    }
    doConnect=false;
    Log.println("[BMS] BLE connected");

    discoveryStarted=millis();
    discoveryCancelled=false;
    discovering=discoveryResult && xTaskCreate(discoverLink,"GATT",6144,nullptr,1,nullptr)==pdPASS;
    if(!discovering){
        pClient->disconnect();doConnect=true;
        Log.println("[ERROR] GATT allocation failed");
    }
}

// ---------- Telemetry getters ----------
float bms_getVoltage() { return currentVoltage; }
float bms_getTemperature() { return currentTemps[0]; }
float bms_getTemperature2() { return currentTemps[1]; }
float bms_getTemperature3() { return currentTemps[2]; }
float bms_getTemperature4() { return currentTemps[3]; }
int16_t bms_getRawTemperature(uint8_t index) { return index < 4 ? currentRawTemps[index] : 0; }
uint8_t bms_getTemperatureAbsentMask() { return currentTempAbsentMask; }
uint32_t bms_checksumErrorCount() { return badChecksum; }
uint32_t bms_invalidFrameCount() { return invalidFrames; }
uint32_t bms_getLastFrameAgeMs() { return (!freshTelemetry || !connected || lastNotifyMs == 0) ? UINT32_MAX : millis() - lastNotifyMs; }
uint8_t bms_getCellCount() { return currentCellCount; }
float bms_getCellVoltage(uint8_t index) { return (index < 32 && cellDataValid) ? cellVoltages[index] : 0.0f; }
bool bms_hasCellData() { return bms_isConnected() && cellDataValid; }
bool bms_cellVoltageProtectionLimits(float& uvp, float& ovp) {
    if (!settingsFrameValid || !isCommandSupported(2) || !isCommandSupported(4)) return false;
    const uint32_t low=getRawSetting(2), high=getRawSetting(4);
    if (low < 500 || low > 5000 || high < 500 || high > 5000 || low >= high) return false;
    uvp=low*0.001f; ovp=high*0.001f; return true;
}
float bms_remainingAh(){
    return bms_isConnected() && fullMah && fullMah<=105100 && remainingMah<=fullMah ?
        remainingMah*0.001f:NAN;
}
float bms_getCurrent() { return currentAmps; }
uint8_t bms_getSOC() { return currentSoc; }
bool bms_linkUp() { return connected && !service && pClient && pClient->isConnected() && linkEvents.state()==1; }
int8_t bms_chargerFlag() { return bms_isConnected() && chargerFlag<=1 ? int8_t(chargerFlag) : -1; }
float bms_capacityPct() {
    return bms_isConnected() && fullMah && fullMah<=105100 && remainingMah<=fullMah
        ? 100.0f*remainingMah/fullMah : NAN;
}
bool bms_isConnected() { return bms_linkUp() && activated && freshTelemetry && (millis() - lastNotifyMs < BMS_TIMEOUT_MS); }

// ---------- Settings getters ----------
bool bms_hasSettings() { return bms_isConnected() && settingsFrameValid && (millis() - settingsReceivedMs < 60000); }

bool bms_requestSettings() {
    if (!bms_isConnected()) return false;
    if(millis()-lastSettingsRequestMs < 2000) return false;
    lastSettingsRequestMs=millis();
    return sendReadCommand(0x96);
}

int8_t bms_chargeMos(){return bms_isConnected() ? chargeMos : -1;}
float bms_mosTemperature(){return bms_isConnected()?mosTemperature:NAN;}
int8_t bms_dischargeMos(){return bms_isConnected() ? dischargeMos : -1;}

static Magadan::BmsTemperatureProfile temperatureProfile() {
    return {getRawSetting(0x14), getRawSetting(0x15),
            getRawSetting(0x16), getRawSetting(0x17),
            readI32LE(settingsFrame+98), readI32LE(settingsFrame+102)};
}

// Conservative screening for the declared installation only. Does not certify cell safety.
static const char* baseProfileWarning(){
    if(!bms_hasSettings()) return "SETTINGS_UNAVAILABLE";
    const uint8_t required[]={2,3,4,5,7,9,10,20,21,22,23,24,25,28,32,40};
    for(uint8_t reg: required) if(!isCommandSupported(reg)) return "MAP_UNVERIFIED";
    if(configuredCellCount!=4) return "CELL_COUNT";
    if(getRawSetting(0x28)) return "TEMP_DISABLED";
    const uint32_t ovp=getRawSetting(4);
    if(ovp>3650 || ovp<3000 || getRawSetting(7)>ovp || getRawSetting(9)>ovp ||
       getRawSetting(10)>ovp || getRawSetting(5)>=ovp || getRawSetting(2)<2500 ||
       getRawSetting(2)>=getRawSetting(3) || getRawSetting(3)>=getRawSetting(5))
        return "CHECK_LFP_VOLTAGES";
    if(getRawSetting(32)!=105000) return "CHECK_CAPACITY";
    return nullptr;
}
bool bms_mosLimits(float& trip, float& recovery) {
    trip = recovery = NAN;
    if (!bms_hasSettings() || !isCommandSupported(0x1A) || !isCommandSupported(0x1B))
        return false;
    const int32_t high = readI32LE(settingsFrame+106);
    const int32_t low = readI32LE(settingsFrame+110);
    if (high <= low || high > 1500 || low < -400) return false;
    trip = high * 0.1f;
    recovery = low * 0.1f;
    return true;
}
bool bms_baseProfileVerified() { return baseProfileWarning() == nullptr; }
static bool temperatureMapReady() {
    if (!bms_hasSettings()) return false;
    for (uint8_t reg=0x14; reg<=0x19; ++reg)
        if (!isCommandSupported(reg)) return false;
    return true;
}
bool bms_cellLimitsApproved() {
    return temperatureMapReady() &&
           temperatureProfile().limits() == Magadan::BmsTemperatureProfile::Limits::Allowed;
}
static const char* profileWarning(){
    if (temperatureMapReady()) {
        if (const char* warning = temperatureProfile().warning()) return warning;
    }
    if (const char* base = baseProfileWarning()) return base;
    float high, low;
    return bms_mosLimits(high, low) ? nullptr : "MOS_LIMITS_UNVERIFIED";
}
const char* bms_profileWarning() { return profileWarning(); }
bool bms_profileReady() {
    const char* warning = profileWarning();
    static uint32_t lastReport = 0;

    if (millis() - lastReport >= 5000) {
        lastReport = millis();

        Log.printf(
            "[PROFILE] ready=%u reason=%s\n",
            warning == nullptr,
            warning ? warning : "OK"
        );

        if (bms_hasSettings()) {
            Log.printf("[PROFILE] reportedTemperatureMatch=%u\n",
                          temperatureProfile().matchesReportedSettings());
            if (isCommandSupported(0x1a) && isCommandSupported(0x1b)) {
                Log.printf("[PROFILE] mosOtp=%.1f mosRecovery=%.1f\n",
                              readI32LE(settingsFrame+106)*0.1f, readI32LE(settingsFrame+110)*0.1f);
            }
            Log.printf(
                "[PROFILE] cells=%u capacity=%.1f Ah\n",
                configuredCellCount,
                getRawSetting(32) / 1000.0f
            );

            Log.printf(
                "[PROFILE] coldCharge=%.1f recovery=%.1f\n",
                readI32LE(settingsFrame+98)*0.1f,
                readI32LE(settingsFrame+102)*0.1f
            );

            Log.printf(
                "[PROFILE] hotCharge=%.1f recovery=%.1f\n",
                getRawSetting(20)*0.1f,
                getRawSetting(21)*0.1f
            );

            Log.printf(
                "[PROFILE] hotDischarge=%.1f recovery=%.1f\n",
                getRawSetting(22)*0.1f,
                getRawSetting(23)*0.1f
            );

            Log.printf(
                "[PROFILE] UVP=%.3f UVPR=%.3f OVP=%.3f OVPR=%.3f\n",
                getRawSetting(2)*0.001f,
                getRawSetting(3)*0.001f,
                getRawSetting(4)*0.001f,
                getRawSetting(5)*0.001f
            );

            Log.printf(
                "[PROFILE] tempDisabled=%lu\n",
                static_cast<unsigned long>(getRawSetting(40))
            );
        }
    }

    return warning == nullptr;
}

String bms_getSettingsJson() {
    DynamicJsonDocument doc(JSON_ARRAY_SIZE(SETTING_COUNT)+SETTING_COUNT*JSON_OBJECT_SIZE(13)+4096);
    doc["valid"] = bms_hasSettings();
    doc["connected"] = bms_isConnected();
    doc["configuredCellCount"] = configuredCellCount;
    doc["ageMs"] = settingsFrameValid ? (millis() - settingsReceivedMs) : 0;
    doc["revision"] = settingsRevision;
    JsonArray items = doc.createNestedArray("items");
    for (size_t i = 0; i < SETTING_COUNT; i++) {
        const SettingDef& def = SETTING_DEFS[i];
        JsonObject item = items.createNestedObject();
        item["reg"] = def.reg;
        item["label"] = def.label;
        item["group"] = def.group;
        item["unit"] = def.unit;
        item["type"] = def.isBool ? "bool" : "number";
        if(bms_hasSettings() && isCommandSupported(def.reg)) item["value"]=getDisplaySetting(def);
        else item["value"]=nullptr;
        item["decimals"] = def.decimals;
        item["min"] = def.minValue;
        item["max"] = def.maxValue;
        item["supported"] = isCommandSupported(def.reg);
        item["editable"] = false; // Read-only settings export.
    }
    if(doc.overflowed()) return "";
    String json;
    if(serializeJson(doc, json)!=measureJson(doc))return "";
    return json;
}

bool bms_writeSetting(uint8_t, float, const String&, String& error) {
    error = "BMS доступна только для чтения";
    return false;
}

String bms_getWriteStatusJson() {
    return R"({"state":"locked","register":0,"message":"Только чтение","busy":false})";
}

void bms_diagnostics(JsonObject obj){
    obj["discovering"]=discovering;
    obj["mosC"]=bms_mosTemperature();
    obj["chargeMos"]=nullptr;
    obj["dischargeMos"]=nullptr;
    obj["chargeUtpC"]=nullptr;
    obj["chargeRecoveryC"]=nullptr;
    obj["coldPairMatch"]=bms_hasSettings() && isCommandSupported(24) && isCommandSupported(25)
        && readI32LE(settingsFrame+98)==70 && readI32LE(settingsFrame+102)==100;
    obj["checksumErrors"]=badChecksum;
    obj["invalidFrames"]=invalidFrames;
    const char* warning=profileWarning();
    if(warning) obj["settingsWarning"]=warning;
    else obj["settingsWarning"]=nullptr;
    if(bms_hasSettings()){
        obj["reportedTemperatureMatch"]=temperatureProfile().matchesReportedSettings();
        if(isCommandSupported(20)) obj["chargeOtpC"]=readI32LE(settingsFrame+82)*0.1f;
        if(isCommandSupported(21)) obj["chargeOtpRecoveryC"]=readI32LE(settingsFrame+86)*0.1f;
        if(isCommandSupported(22)) obj["dischargeOtpC"]=readI32LE(settingsFrame+90)*0.1f;
        if(isCommandSupported(23)) obj["dischargeOtpRecoveryC"]=readI32LE(settingsFrame+94)*0.1f;
        if(isCommandSupported(24)) obj["chargeUtpC"]=readI32LE(settingsFrame+98)*0.1f;
        if(isCommandSupported(25)) obj["chargeRecoveryC"]=readI32LE(settingsFrame+102)*0.1f;
        if(isCommandSupported(4)) obj["ovpV"]=getRawSetting(4)*0.001f;
        if(isCommandSupported(32)) obj["configuredAh"]=getRawSetting(32)*0.001f;
    }
    if(deviceInfoFrameValid){obj["hardware"]=hw;obj["software"]=sw;}
    if(bms_isConnected()){
        if(chargeMos>=0) obj["chargeMos"]=bool(chargeMos);
        if(dischargeMos>=0) obj["dischargeMos"]=bool(dischargeMos);
        obj["remainingAh"]=bms_remainingAh();
        obj["fullAh"]=fullMah && fullMah<=105100?fullMah*0.001f:NAN;
        if(cycles!=UINT32_MAX)obj["cycles"]=cycles;
        if(cycleMah!=UINT32_MAX)obj["cycleAh"]=cycleMah*0.001f;
        if(reportedSoh>0 && reportedSoh<=100){
            obj["reportedSohPct"]=reportedSoh;
            obj["reportedLossPct"]=100-reportedSoh;
        }
        if(chargerFlag<=1)obj["chargerFlag"]=bool(chargerFlag);
        obj["powerW"]=bms_getVoltage()*bms_getCurrent();
    }
}

