#include "EnvironmentAnalytics.h"
#include "DashboardAnalytics.h"
#include <Arduino.h>
#include <math.h>
namespace Magadan {
static bool valid(float t){return isfinite(t)&&t>-55&&t<125&&fabsf(t-85.0f)>0.001f;}
void EnvironmentAnalytics::update(SystemSnapshot& s) const {
    s.dewPointC=s.minimumSurfaceC=s.condensationMarginC=NAN;
    s.condensationRisk="UNKNOWN";
    if(!s.environmentFresh||!valid(s.environmentTemp)||!isfinite(s.humidityPct)||
       s.humidityPct<=0||s.humidityPct>100)return;
    const float a=17.62f,b=243.12f;
    const float gamma=logf(s.humidityPct/100.0f)+(a*s.environmentTemp)/(b+s.environmentTemp);
    const float dew=(b*gamma)/(a-gamma);
    const float frost=272.62f*gamma/(22.46f-gamma);
    s.dewPointC=dew;
    const auto estimate=displayTemperatures(s,millis());
    if(!isfinite(estimate.minimum))return;
    // Cell-temperature proxy only: the coldest enclosure surface is not measured.
    const float minT=estimate.minimum;
    const float ref=(minT<0&&gamma<0)?frost:dew;
    s.minimumSurfaceC=minT;s.condensationMarginC=minT-ref;
    if(s.condensationMarginC<=0)s.condensationRisk="CONDENSATION_POSSIBLE";
    else if(s.condensationMarginC<3)s.condensationRisk="HIGH";
    else if(s.condensationMarginC<5)s.condensationRisk="WARNING";
    else s.condensationRisk="NORMAL";
}
}
