#include "BatteryMonitor.h"

#include <Arduino.h>

#include "../../include/config.h"

namespace rd::battery {

namespace {
// Piecewise-linear single-cell LiPo discharge curve (millivolts -> percent).
// Coarse but monotonic; good enough for a UI battery indicator, not a
// calibrated coulomb-counter fuel gauge.
struct CurvePoint { uint16_t mv; uint8_t pct; };
constexpr CurvePoint kCurve[] = {
    {3300, 0}, {3500, 5}, {3600, 10}, {3700, 20}, {3750, 30}, {3800, 40},
    {3850, 50}, {3900, 60}, {3950, 70}, {4000, 80}, {4100, 90}, {4200, 100},
};
constexpr size_t kCurveLen = sizeof(kCurve) / sizeof(kCurve[0]);
}  // namespace

void BatteryMonitor::begin() {
    pinMode(pins::BATTERY_ADC, INPUT);
    if (features::CHARGE_DETECT_ENABLED) {
        pinMode(pins::CHARGE_DETECT, INPUT_PULLUP);
    }
    update();
    prevVoltageMv_ = voltageMv_;
}

uint8_t BatteryMonitor::voltageToPercent(uint16_t mv) {
    if (mv <= kCurve[0].mv) return kCurve[0].pct;
    if (mv >= kCurve[kCurveLen - 1].mv) return kCurve[kCurveLen - 1].pct;

    for (size_t i = 0; i + 1 < kCurveLen; i++) {
        const CurvePoint& a = kCurve[i];
        const CurvePoint& b = kCurve[i + 1];
        if (mv >= a.mv && mv <= b.mv) {
            const float t = static_cast<float>(mv - a.mv) / static_cast<float>(b.mv - a.mv);
            return static_cast<uint8_t>(a.pct + t * (b.pct - a.pct));
        }
    }
    return 0;
}

void BatteryMonitor::update() {
    prevVoltageMv_ = voltageMv_;

    // analogReadMilliVolts() applies the ESP32 ADC calibration curve so the
    // result is real millivolts at the pin, not a raw 12-bit code.
    const uint32_t pinMv = analogReadMilliVolts(pins::BATTERY_ADC);
    voltageMv_ = static_cast<uint16_t>(pinMv * kDividerRatio);
    level_ = voltageToPercent(voltageMv_);

    if (features::CHARGE_DETECT_ENABLED) {
        charging_ = (digitalRead(pins::CHARGE_DETECT) == LOW);
    } else {
        // Fallback heuristic: a sustained rising voltage trend implies the
        // charger is connected. Not reliable under load (e.g. riding while
        // charging via a hub dynamo) -- wire CHARGE_DETECT_ENABLED + the
        // charger IC's STAT pin for a real signal per docs/WIRING.md.
        charging_ = voltageMv_ > prevVoltageMv_ + 3;
    }
}

rd::ble::codec::BatteryStatus BatteryMonitor::snapshot() const {
    rd::ble::codec::BatteryStatus s;
    s.level = level_;
    s.charging = charging_;
    s.voltageMv = voltageMv_;
    s.lowBattery = isLowBattery();
    return s;
}

}  // namespace rd::battery
