#pragma once
#include "SourceMonitor.h"

namespace Magadan {
enum class RequestMode : uint8_t { Off, Manual, Auto };
enum class RequestReason : uint8_t { None, Disabled, SourceLow, SourceUnknown, SocLow, SocUnknown, EnvWarm, EnvUnknown };

inline const char* requestReasonName(RequestReason r) {
    switch(r){
        case RequestReason::None:return "NONE";
        case RequestReason::Disabled:return "DISABLED";
        case RequestReason::SourceLow:return "SOURCE_LOW";
        case RequestReason::SourceUnknown:return "SOURCE_UNKNOWN";
        case RequestReason::SocLow:return "SOC_LOW";
        case RequestReason::SocUnknown:return "SOC_UNKNOWN";
        case RequestReason::EnvWarm:return "ENV_WARM";
        case RequestReason::EnvUnknown:return "ENV_UNKNOWN";
    }
    return "UNKNOWN";
}

struct HeatRequest {
    RequestMode mode=RequestMode::Off;
    RequestReason reason=RequestReason::Disabled;
    bool enabled=false;
    uint8_t duty=0;
};

// Operator intent ONLY. Independent output safety must still authorize
// every nonzero duty. This policy must never be used as a physical permit.
inline HeatRequest evaluateHeatRequest(const SystemSnapshot& s, uint32_t now) {
    HeatRequest r;
    if(s.manualHeat.active(now)){
        r.mode=RequestMode::Manual;
        r.reason=RequestReason::None;
        r.duty=uint8_t(s.manualHeat.requestedDuty());
        r.enabled=r.duty!=0;
        return r;
    }
    if(!s.heatingEnabled)return r;
    r.mode=RequestMode::Auto;
    const auto source=SourceMonitor::detect(s.ina,now);
    if(source!=SourceState::Present){
        r.reason=source==SourceState::Absent?RequestReason::SourceLow:RequestReason::SourceUnknown;
        return r;
    }
    const auto& b=s.battery;
    if(!b.frameFresh||b.frameAgeMs>2500u||!isfinite(b.soc)||b.soc<0.0f||b.soc>100.0f){
        r.reason=RequestReason::SocUnknown;return r;
    }
    if(b.soc<=20.0f){r.reason=RequestReason::SocLow;return r;}
    if(!s.environmentFresh||!s.environmentSht40||now-s.environmentSampleMs>5000u||!isfinite(s.environmentTemp)){
        r.reason=RequestReason::EnvUnknown;return r;
    }
    if(s.environmentTemp>=15.0f){r.reason=RequestReason::EnvWarm;return r;}
    r.reason=RequestReason::None;
    r.enabled=true;
    // Linear actual PWM: -50 C = full on; +15 C = off.
    // 255 encodes all 256 hardware ticks, not a 99.6% endpoint.
    const float fraction=(15.0f-s.environmentTemp)/65.0f;
    const unsigned ticks=fraction>=1.0f?256u:unsigned(fraction*256.0f+0.5f);
    r.duty=uint8_t(ticks>=255u?255u:ticks);
    r.enabled=r.duty!=0;
    return r;
}
}
