// PowerManager — low-battery mode + deep-sleep/wake-on-button power
// management. Owns the decision of *when* to sleep; main.cpp/display
// still own turning the backlight/panel off before the actual
// esp_deep_sleep_start() call (see docs/WIRING.md power section: target
// < 20uA with display fully powered down).
//
// Device-only (esp_sleep_* is ESP-IDF); not compiled under `native`.
#pragma once

#include <cstdint>

namespace rd::battery {

enum class PowerState { Active, LowBattery, Sleeping };

class PowerManager {
public:
    // `autoSleepSec` / `screenTimeoutSec` mirror the current Settings
    // values (docs/BLE_PROTOCOL.md §3.6); call updateTimeouts() whenever
    // SettingsManager reports a change.
    void updateTimeouts(uint16_t autoSleepSec, uint16_t screenTimeoutSec);

    // Call on any user activity (button press, encoder turn) to reset the
    // inactivity clock.
    void noteActivity(uint32_t nowMs);

    // Call once per lvglTask/sensorTask tick with the current battery
    // level and whether a ride is in progress (sleep is suppressed while
    // actively riding regardless of the inactivity timer).
    void update(uint32_t nowMs, uint8_t batteryLevelPct, bool rideActive);

    PowerState state() const { return state_; }

    // True once screenTimeoutSec has elapsed with no activity. Backlight
    // dimming/off is a display-layer concern (display/LvglPort.cpp), kept
    // separate from the sleep/wake state machine because it also applies
    // mid-ride (deep sleep is suppressed while riding, but the backlight
    // still shouldn't stay at full brightness indefinitely).
    bool shouldDimBacklight(uint32_t nowMs) const;

    // True once autoSleepSec has elapsed with no activity AND no ride is
    // active (see update()). main.cpp checks this after update() to decide
    // whether to power the panel down and call enterDeepSleep().
    bool shouldEnterDeepSleep() const { return state_ == PowerState::Sleeping; }

    // True exactly once, the tick sleep should actually be entered
    // (backlight already off, panel already suspended by the caller).
    // Configures the button GPIO as an RTC wake source and calls
    // esp_deep_sleep_start() -- does not return.
    void enterDeepSleep();

private:
    uint16_t autoSleepSec_ = 30;
    uint16_t screenTimeoutSec_ = 60;
    uint32_t lastActivityMs_ = 0;
    PowerState state_ = PowerState::Active;
};

}  // namespace rd::battery
