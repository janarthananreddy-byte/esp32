#include "PowerManager.h"

#include <esp_sleep.h>

#include "../../include/config.h"
#include "../utils/Logger.h"

namespace rd::battery {

void PowerManager::updateTimeouts(uint16_t autoSleepSec, uint16_t screenTimeoutSec) {
    autoSleepSec_ = autoSleepSec;
    screenTimeoutSec_ = screenTimeoutSec;
}

void PowerManager::noteActivity(uint32_t nowMs) {
    lastActivityMs_ = nowMs;
    if (state_ != PowerState::Sleeping) {
        // Any interpretation of "LowBattery" as a distinct state is purely
        // informational for the UI (see snapshot in BatteryMonitor);
        // activity does not clear it, only charging/level does, so leave
        // state_ alone here beyond ensuring we're not stuck mid-transition.
    }
}

bool PowerManager::shouldDimBacklight(uint32_t nowMs) const {
    return (nowMs - lastActivityMs_) >= static_cast<uint32_t>(screenTimeoutSec_) * 1000u;
}

void PowerManager::update(uint32_t nowMs, uint8_t batteryLevelPct, bool rideActive) {
    const uint32_t idleMs = nowMs - lastActivityMs_;

    if (batteryLevelPct <= 5) {
        state_ = PowerState::LowBattery;
    } else if (state_ == PowerState::LowBattery && batteryLevelPct > 5) {
        state_ = PowerState::Active;
    }

    // Deep sleep is suppressed entirely while a ride is in progress -- a
    // rider expects the head unit to stay awake and keep logging even if
    // they stop pedaling at a red light for a minute (docs/DESIGN_SPEC.md
    // doesn't cover this explicitly; this mirrors how dedicated bike
    // computers behave and matches autoSleepSec being much shorter than a
    // plausible mid-ride pause).
    if (rideActive) {
        if (state_ == PowerState::Sleeping) state_ = PowerState::Active;
        return;
    }

    if (idleMs >= static_cast<uint32_t>(autoSleepSec_) * 1000u) {
        state_ = PowerState::Sleeping;
    }
}

void PowerManager::enterDeepSleep() {
    RD_LOGI("PowerManager", "entering deep sleep, wake on button GPIO%d", pins::BUTTON_MAIN);

    // Wake when the (active-low) button is pulled down. ext0 requires an
    // RTC-capable GPIO -- GPIO0 qualifies on ESP32-S3.
    esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(pins::BUTTON_MAIN), 0 /* wake on LOW */);
    esp_deep_sleep_start();
    // Does not return.
}

}  // namespace rd::battery
