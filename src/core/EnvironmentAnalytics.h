#pragma once
#include "Telemetry.h"
namespace Magadan {
class EnvironmentAnalytics {
public:
    void update(SystemSnapshot& snapshot) const;
};
}
