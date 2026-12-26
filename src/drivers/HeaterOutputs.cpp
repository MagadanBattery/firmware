#include "DualLogger.h"
#include "HeaterOutputs.h"
#include "../board/BoardPins.h"
#include "driver/ledc.h"
#include "esp_err.h"

namespace Magadan {

// 256 ticks per PWM period. A uint8_t duty has range 0..255.
// At high duty the phase is shortened to avoid an edge beyond the period.
static const char* pwmFaultStage = "NONE";
static esp_err_t pwmFaultCode = ESP_OK;

static constexpr uint32_t kHeaterHpoint[3] = {
    0, 64, 127
};
static void driveLow(uint8_t pin) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
}

void HeaterOutputs::begin() {
    for (uint8_t pin : BoardPins::kHeaterPins) driveLow(pin);
    lock_ = xSemaphoreCreateMutex();
    if (!lock_) return;
    for (uint8_t z = 0; z < 3; ++z) {
        attached_[z] = ledcAttachChannel(
            BoardPins::kHeaterPins[z], 1000, 8, z
        );

        if (!attached_[z]) {
            pwmFaultStage = "ATTACH_CHANNEL";
            pwmFaultCode = ESP_FAIL;
            failOff();
            return;
        }

        if (!writeDuty(z, 0)) {
            failOff();
            return;
        }
    }

    // Find the timer actually configured by Arduino.
    int selectedTimer = -1;

    for (int i = 0; i < 4; ++i) {

        const uint32_t frequency = ledc_get_freq(
            LEDC_LOW_SPEED_MODE,
            static_cast<ledc_timer_t>(i)
        );

        Log.printf("[PWM TIMER] id=%d freq=%lu\n",
            i, static_cast<unsigned long>(frequency));

        if (frequency >= 990 &&
            frequency <= 1010 &&
            selectedTimer < 0) {

            selectedTimer = i;
        }
    }

    if (selectedTimer < 0) {
        pwmFaultStage = "TIMER_NOT_FOUND";
        pwmFaultCode = ESP_ERR_INVALID_STATE;
        failOff();
        return;
    }

    for (uint8_t z = 0; z < 3; ++z) {

        const esp_err_t result = ledc_bind_channel_timer(
            LEDC_LOW_SPEED_MODE,
            static_cast<ledc_channel_t>(z),
            static_cast<ledc_timer_t>(selectedTimer)
        );

        if (result != ESP_OK) {
            pwmFaultStage = "BIND_TIMER";
            pwmFaultCode = result;
            failOff();
            return;
        }

        if (!writeDuty(z, 0)) {
            failOff();
            return;
        }
    }
    esp_timer_create_args_t args{};
    args.callback = checkDeadline;
    args.arg = this;
    args.name = "mat_guard";
    esp_err_t result = esp_timer_create(&args, &watchdog_);

    if (result != ESP_OK) {
        pwmFaultStage = "WATCHDOG_CREATE";
        pwmFaultCode = result;
        failOff();
        return;
    }

    result = esp_timer_start_periodic(watchdog_, 50000);

    if (result != ESP_OK) {
        pwmFaultStage = "WATCHDOG_START";
        pwmFaultCode = result;
        failOff();
        return;
    }
    __atomic_store_n(&ready_, true, __ATOMIC_RELEASE);
    Log.printf(
        "[PWM PHASE] READY timer=%d freq=1000 hpoint=0,64,127 maxDuty=255 adaptivePhase=1\n",
        selectedTimer
    );
}

bool HeaterOutputs::writeDuty(uint8_t z, uint8_t duty) {
    if (z >= 3 || !attached_[z])
        return false;

    // Preserve phase offsets for partial PWM. Logical 255 is the full-on
    // endpoint: 256 timer ticks with hpoint zero (ESP32-S3, 8-bit LEDC).
    const uint32_t maxPhase = 255u - static_cast<uint32_t>(duty);
    const uint32_t nominalPhase = kHeaterHpoint[z];
    const uint32_t phase = duty == 0 ? 0u :
        (nominalPhase < maxPhase ? nominalPhase : maxPhase);

    // Existing driver mutex serializes access.
    const auto channel =
        static_cast<ledc_channel_t>(z);

    esp_err_t result = ledc_set_duty_with_hpoint(
        LEDC_LOW_SPEED_MODE,
        channel,
        pwmHardwareTicks(duty),
        phase
    );

    if (result == ESP_OK) {
        result = ledc_update_duty(
            LEDC_LOW_SPEED_MODE,
            channel
        );
    }

    if (result != ESP_OK) {
        pwmFaultStage = "WRITE_DUTY";
        pwmFaultCode = result;
        return false;
    }
    __atomic_store_n(&applied_[z], duty, __ATOMIC_RELAXED);
    return true;
}

// Latch failures until reboot. Reclaim the pins even if an LEDC write failed.
void HeaterOutputs::failOff() {
    __atomic_store_n(&ready_, false, __ATOMIC_RELEASE);
    validMs_ = 0;

    // Stop all active channels before detaching any pin.
    for (uint8_t z = 0; z < 3; ++z) {
        if (attached_[z]) {
            ledc_stop(
                LEDC_LOW_SPEED_MODE,
                static_cast<ledc_channel_t>(z),
                0
            );
        }
    }

    for (uint8_t z = 0; z < 3; ++z) {
        const uint8_t pin = BoardPins::kHeaterPins[z];

        if (attached_[z]) {
            ledcDetach(pin);
            attached_[z] = false;
        }

        driveLow(pin);
        __atomic_store_n(&applied_[z], 0, __ATOMIC_RELAXED);
    }

    Log.printf("[PWM FAIL] stage=%s error=%s code=%d\n",
        pwmFaultStage,
        esp_err_to_name(pwmFaultCode),
        static_cast<int>(pwmFaultCode));
}

void HeaterOutputs::checkDeadline(void* context) {
    auto& out = *static_cast<HeaterOutputs*>(context);
    if (xSemaphoreTake(out.lock_, 0) != pdTRUE) return;
    out.expire(millis());
    xSemaphoreGive(out.lock_);
}

void HeaterOutputs::expire(uint32_t now) {
    if (!validMs_ || now - last_ < validMs_) return;
    // Expired measurement/control lease: turn every output OFF on the
    // watchdog task, but do not permanently disable a functioning driver.
    // Application must consume this event, requalify and restart from zero.
    validMs_ = 0;
    for (uint8_t z = 0; z < 3; ++z) {
        if (!writeDuty(z, 0)) { failOff(); return; }
    }
    __atomic_add_fetch(&deadlineExpirations_, 1u, __ATOMIC_RELAXED);
    __atomic_store_n(&deadlineExpired_, true, __ATOMIC_RELEASE);
}

bool HeaterOutputs::apply(const HeatPermit& permit, const uint8_t (&duty)[3], uint32_t validMs) {
    if (!ready() || xSemaphoreTake(lock_, portMAX_DELAY) != pdTRUE) return false;
    const uint32_t now = millis();
    expire(now);
    // Expiration can race with the main loop's earlier safety evaluation.
    // Do not accept the old permit until Application has observed the event.
    if (__atomic_load_n(&deadlineExpired_, __ATOMIC_ACQUIRE)) {
        xSemaphoreGive(lock_);
        return ready();
    }
    bool active = false;
    for (uint8_t z = 0; ready() && z < 3; ++z) {
        // A nonzero request alone cannot energise a blocked zone.
        const bool allowed = validMs && permit.allowed && permit.request.enabled && permit.reason == HeatBlock::None &&
                             (permit.mode == HeatMode::Manual || permit.mode == HeatMode::ChargePreheat) &&
                             permit.zone[z] == HeatBlock::None;
        const uint8_t target = allowed ? duty[z] : 0;
        if (target != applied_[z] && !writeDuty(z, target)) failOff();
        active |= target != 0;
    }
    last_ = now;
    validMs_ = active && ready() ? validMs : 0;
    xSemaphoreGive(lock_);
    return ready();
}

void HeaterOutputs::allOff() {
    const uint8_t zeros[3] = {};
    apply(HeatPermit{}, zeros, 0);
}
}
