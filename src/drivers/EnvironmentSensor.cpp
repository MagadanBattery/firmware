#include "DualLogger.h"
#include "EnvironmentSensor.h"
#include <math.h>

namespace Magadan {
uint8_t EnvironmentSensor::crc8(const uint8_t* data,uint8_t len) {
    uint8_t crc=0xFF;
    for(uint8_t i=0;i<len;i++) {
        crc^=data[i];
        for(uint8_t b=0;b<8;b++)
            crc=(crc&0x80)?static_cast<uint8_t>((crc<<1)^0x31):static_cast<uint8_t>(crc<<1);
    }
    return crc;
}
void EnvironmentSensor::begin() {
    Wire.begin(8,9);
    Wire.setClock(100000);
    Wire.setTimeOut(25);
    probe();
}
void EnvironmentSensor::probe(){
    kind_=Kind::None;address_=0;
    auto ping=[](uint8_t a){Wire.beginTransmission(a);return Wire.endTransmission()==0;};
    if(ping(0x44)){kind_=Kind::Sht40;address_=0x44;}
    else if(ping(0x45)){kind_=Kind::Sht40;address_=0x45;}
    else if(ping(0x38)){kind_=Kind::Aht20;address_=0x38;}
    if(kind_==Kind::Aht20) {
        Wire.beginTransmission(address_);Wire.write(0xBE);Wire.write(0x08);Wire.write(0x00);
        Wire.endTransmission();delay(10);
    }
    Log.printf("[ENV] I2C SDA=8 SCL=9 address=0x%02X type=%s\n",address_,
                  kind_==Kind::Sht40?"SHT40":kind_==Kind::Aht20?"AHT20":"NOT_FOUND");
}
bool EnvironmentSensor::read(float& t,float& rh) {
    uint8_t d[6]={};
    if(kind_==Kind::None)return false;
    Wire.beginTransmission(address_);
    if(kind_==Kind::Sht40) Wire.write(0xFD);
    else {Wire.write(0xAC);Wire.write(0x33);Wire.write(0x00);}
    if(Wire.endTransmission()!=0)return false;
    delay(kind_==Kind::Sht40?10:85);
    if(Wire.requestFrom(static_cast<int>(address_),6)!=6)return false;
    for(uint8_t i=0;i<6;i++)d[i]=Wire.read();
    if(kind_==Kind::Sht40) {
        if(crc8(d,2)!=d[2])return false;
        uint16_t rt=(uint16_t(d[0])<<8)|d[1],rhraw=(uint16_t(d[3])<<8)|d[4];
        t=-45.0f+175.0f*rt/65535.0f;
        rh=crc8(d+3,2)==d[5] ? -6.0f+125.0f*rhraw/65535.0f : NAN;
    } else {
        if(d[0]&0x80)return false;
        uint32_t hr=(uint32_t(d[1])<<12)|(uint32_t(d[2])<<4)|(d[3]>>4);
        uint32_t tr=(uint32_t(d[3]&0x0F)<<16)|(uint32_t(d[4])<<8)|d[5];
        rh=hr*100.0f/1048576.0f;
        t=tr*200.0f/1048576.0f-50.0f;
    }
    if(!isfinite(t)||t<=-55||t>=125)return false;
    // Invalid humidity does not invalidate a verified temperature word.
    if(isfinite(rh))rh=fminf(100.0f,fmaxf(0.0f,rh));
    return true;
}
void EnvironmentSensor::update(SystemSnapshot& s,uint32_t now) {
    if(now-lastReadMs_<2000)return;
    lastReadMs_=now;
    // A cold/startup I2C failure is not permanent. Rediscover a lost sensor.
    if(kind_==Kind::None)probe();
    float t=NAN,rh=NAN;
    if(read(t,rh)) {
        s.environmentTemp=t;s.humidityPct=rh;s.environmentFresh=true;
        s.environmentSampleMs=now;s.environmentSht40=kind_==Kind::Sht40;
        lastGoodMs_=now;failures_=0;
        Log.printf("[ENV] T=%.2f C RH=%.1f%%\n",t,rh);
    } else {
        s.environmentFresh=false;s.environmentSht40=false;
        if(++failures_>=3){kind_=Kind::None;failures_=0;}
        if(lastGoodMs_==0 || now-lastGoodMs_>5000) {
            s.environmentTemp=NAN;s.humidityPct=NAN;
        }
        Log.println("[ENV] read failed");
    }
}
}
