#pragma once
#include <stdint.h>

namespace Magadan {
// JK02_32S settings frame 0x01. IDs 0x14..0x19, four-byte LE fields
// at offsets 82..102. MOS protection is separate (0x1A/0x1B, 106/110).
struct BmsTemperatureProfile {
    uint32_t hotCharge, hotRecovery, hotDischarge, dischargeRecovery;
    int32_t coldCharge, coldRecovery;

    bool matchesReportedSettings() const {
        return hotCharge == 700 && hotRecovery == 600 &&
               hotDischarge == 700 && dischargeRecovery == 600 &&
               coldCharge == 70 && coldRecovery == 100;
    }

    // Read-only screening for the LF105 installation. Recognising a controller
    // preset is independent of permission to heat. Live trips are in SafetySupervisor.
    enum class Limits { Allowed, Cold, Recovery, BothHigh, ChargeHigh, DischargeHigh, ChargePair };
    Limits limits() const {
        if (coldCharge != 70 || coldRecovery != 100) return Limits::Cold;
        if (hotCharge <= hotRecovery || hotDischarge <= dischargeRecovery)
            return Limits::Recovery;
        // The observed 70/60 controller profile is recognized for diagnostics.
        // This does not approve it for cell heating. warning() remains explicit.
        if (hotCharge == 700 && hotRecovery == 600 &&
            hotDischarge == 700 && dischargeRecovery == 600)
            return Limits::Allowed;
        if (hotCharge > 550 && hotDischarge > 550) return Limits::BothHigh;
        if (hotCharge > 550) return Limits::ChargeHigh;
        if (hotDischarge > 550) return Limits::DischargeHigh;
        if (hotCharge != 550 || hotRecovery != 500) return Limits::ChargePair;
        return Limits::Allowed;
    }
    const char* warning() const {
        switch (limits()) {
            case Limits::Cold: return "CHECK_COLD_CHARGE";
            case Limits::Recovery: return "CHECK_OTP_RECOVERY";
            case Limits::BothHigh: return "EVE_LF105_TEMP_LIMITS_EXCEEDED";
            case Limits::ChargeHigh: return "CELL_OTP_CHARGE_ABOVE_55";
            case Limits::DischargeHigh: return "CELL_OTP_DISCHARGE_ABOVE_55";
            case Limits::ChargePair: return "CHECK_HOT_CHARGE_55_50";
            case Limits::Allowed: return nullptr;
        }
        return "MAP_UNVERIFIED";
    }
};
}
