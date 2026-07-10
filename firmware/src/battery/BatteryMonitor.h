// BatteryMonitor — ADC fuel-gauge read + charge detection + low-battery
// flag. Pure sensor abstraction: the "notify on >=1% change or charge-flip,
// min interval 5s" policy from docs/BLE_PROTOCOL.md §3.2/§4 lives in
// bluetooth/GattServer, not here — this class just reports current truth.
//
// Device-only (uses analogRead/digitalRead); not compiled under `native`.
#pragma once

#include <cstdint>

#include "../bluetooth/codecs/BatteryCodec.h"

namespace rd::battery {

class BatteryMonitor {
public:
    void begin();

    // Samples the ADC (and charge-detect pin, if wired) and updates the
    // internal state. Call from sensorTask, a few times per second is
    // plenty — battery voltage does not change quickly.
    void update();

    uint8_t levelPercent() const { return level_; }
    uint16_t voltageMv() const { return voltageMv_; }
    bool isCharging() const { return charging_; }
    bool isLowBattery() const { return level_ <= kLowBatteryThresholdPct && !charging_; }

    rd::ble::codec::BatteryStatus snapshot() const;

private:
    static constexpr uint8_t kLowBatteryThresholdPct = 15;

    // Resistor divider on pins::BATTERY_ADC per docs/WIRING.md ("via
    // resistor divider (2:1)") -- ADC reads half of pack voltage.
    static constexpr float kDividerRatio = 2.0f;

    uint16_t voltageMv_ = 3980;
    uint8_t level_ = 100;
    bool charging_ = false;

    uint16_t prevVoltageMv_ = 0;  // used for the trend-based charge inference fallback

    static uint8_t voltageToPercent(uint16_t mv);
};

}  // namespace rd::battery
