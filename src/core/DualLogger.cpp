#include "DualLogger.h"
#include <string.h>

DualLogger Log;
namespace {
constexpr size_t ringCapacity = 16384;
static char ring[ringCapacity];
static char line[320];
static size_t lineSize = 0, ringUsed = 0;
static uint32_t total = 0;
static bool tooLong = false;
static portMUX_TYPE logMux = portMUX_INITIALIZER_UNLOCKED;

// Deliberately excludes WEB/WIFI credentials, device serial, and binding addresses.
bool permittedLine(const char* p) {
    constexpr const char* tags[] = {
        "[BMS]", "[BMS TEMP]", "[BMS TEMPERATURES]", "[PROFILE]", "[ENV]",
        "[INA]", "[SOURCE]", "[SOURCE AUTO]", "[CLIMATE]", "[SAFETY]",
        "[ZONES]", "[PWM]", "[PWM TIMER]", "[PWM PHASE]", "[PWM FAIL]",
        "[FAULT]", "[RESET]", "[HISTORY]", "[WEEK]", "[DS18B20]",
        "[MAT TEMP]", "[DRIVE]", "[TEMP COMP]", "[HEAT CURVE]", "[MagadanBattery]", "[ERROR]",
        "[MANUAL]", "[CHIP TEMP]", "[CHARGE SAFETY]", "[RECOVERY]", "[HEAT MODE]"
    };
    if (strstr(p,"PASSWORD") || strstr(p,"password") || strstr(p,"MGD-") ||
        strstr(p,"Authorization") || strstr(p,"token=") || strstr(p,"api_key") ||
        strstr(p,"sk-")) return false;
    for (const char* tag : tags) if (!strncmp(p,tag,strlen(tag))) return true;
    return false;
}
void appendByte(char c) {
    ring[total % ringCapacity] = c;
    ++total;
    if (ringUsed < ringCapacity) ++ringUsed;
}
void capture(const uint8_t* data, size_t size) {
    // At most a small chunk of work under the lock. Never allocate or do I/O here.
    for (size_t base=0; base<size; base+=128) {
        const size_t count = (size-base<128)?size-base:128;
        portENTER_CRITICAL(&logMux);
        for (size_t i=0;i<count;++i) {
            const char c=char(data[base+i]);
            if (c=='\r') continue;
            if (c=='\n') {
                line[lineSize]=0;
                if (!tooLong && lineSize && permittedLine(line)) {
                    for (size_t j=0;j<lineSize;++j) appendByte(line[j]);
                    appendByte('\n');
                }
                lineSize=0;tooLong=false;
            } else if (c>=32 && c<=126) {
                if(lineSize<sizeof(line)-1)line[lineSize++]=c;
                else tooLong=true;
            } else tooLong=true;
        }
        portEXIT_CRITICAL(&logMux);
    }
}
}
size_t DualLogger::write(uint8_t value) {
    const size_t n=Serial.write(value);
    if(n)capture(&value,1);
    return n;
}
size_t DualLogger::write(const uint8_t* data,size_t size) {
    const size_t n=Serial.write(data,size);
    if(n)capture(data,n);
    return n;
}
size_t DualLogger::monitorRead(uint32_t since,char* out,size_t capacity,
                               uint32_t& next,bool& dropped) {
    if(!capacity){next=since;dropped=false;return 0;}
    portENTER_CRITICAL(&logMux);
    uint32_t available = total-since;
    dropped = available>ringUsed;
    if(dropped){since=total-static_cast<uint32_t>(ringUsed);available=static_cast<uint32_t>(ringUsed);
        // The circular buffer may have overwritten half of the first line.
        while(available && ring[since%ringCapacity]!='\n'){++since;--available;}
        if(available){++since;--available;}
    }
    const size_t n = available<capacity-1?available:capacity-1;
    for(size_t i=0;i<n;++i)out[i]=ring[(since+static_cast<uint32_t>(i))%ringCapacity];
    out[n]=0;next=since+static_cast<uint32_t>(n);
    portEXIT_CRITICAL(&logMux);
    return n;
}
