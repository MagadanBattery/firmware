#pragma once
#include "SafetySupervisor.h"

namespace Magadan {
class HeaterControl {
public:
    void update(const SystemSnapshot&,const HeatPermit& p,uint32_t){
        // Sole power command, no independent BMS-temperature cap or ramp.
        // Explicit off, a revoked permit, and mode exclusion take effect now.
        const bool active=p.allowed && p.request.enabled && p.reason==HeatBlock::None &&
            (p.mode==HeatMode::Manual || p.mode==HeatMode::ChargePreheat);
        for(unsigned z=0;z<3;++z)
            duty[z]=active && p.zone[z]==HeatBlock::None?p.request.duty:0;
    }
    uint8_t duty[3]={};
};
}
