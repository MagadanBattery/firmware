#pragma once
#include <Arduino.h>
#include "driver/temperature_sensor.h"
#include "../core/Telemetry.h"

namespace Magadan {
// ESP32-S3 die temperature, independent of BLE and the external I2C bus.
// This is advisory diagnostics only, never cell/mat temperature or heat permit.
class BoardTemperature {
public:
    void begin(SystemSnapshot& s) { sample(s,millis()); }
    void update(SystemSnapshot& s,uint32_t now) {
        if(now-lastAttempt_>=2000u)sample(s,now);
    }
private:
    temperature_sensor_handle_t handle_=nullptr;
    bool enabled_=false, coldRange_=true;
    uint32_t lastAttempt_=0;
    bool open() {
        if(!handle_){
            // The documented S3 ranges overlap. The cold range includes -37 C.
            temperature_sensor_config_t config=TEMPERATURE_SENSOR_CONFIG_DEFAULT(-40,20);
            if(!coldRange_){config.range_min=-10;config.range_max=80;}
            if(temperature_sensor_install(&config,&handle_)!=ESP_OK){handle_=nullptr;return false;}
        }
        if(!enabled_)enabled_=temperature_sensor_enable(handle_)==ESP_OK;
        return enabled_;
    }
    void switchRange(){
        if(handle_ && enabled_){
            if(temperature_sensor_disable(handle_)!=ESP_OK)return;
            enabled_=false;
        }
        if(handle_){
            if(temperature_sensor_uninstall(handle_)!=ESP_OK)return;
            handle_=nullptr;
        }
        coldRange_=!coldRange_;
    }
    void sample(SystemSnapshot& s,uint32_t now){
        lastAttempt_=now;
        s.boardTempFresh=false;s.boardTempC=NAN;
        float value=NAN;
        if(!open() || temperature_sensor_get_celsius(handle_,&value)!=ESP_OK ||
            !isfinite(value) || value<(coldRange_?-40.0f:-10.0f) ||
            value>(coldRange_?20.0f:80.0f)){
            switchRange();return;
        }
        s.boardTempC=value;s.boardTempFresh=true;s.boardTempSampleMs=now;
        if(!s.boardBootTempValid){s.boardBootTempC=value;s.boardBootTempValid=true;}
    }
};
}
