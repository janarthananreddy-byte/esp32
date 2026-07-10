// SpeedSensor — interrupt-driven reed/hall pulse counting +
// wheel-circumference-based speed calculation (docs/WIRING.md: "Speed
// reed/hall sensor, GPIO5, interrupt-driven, falling edge").
//
// Device-only (attachInterrupt/IRAM_ATTR); not compiled under `native`.
// The pure math (pulses -> km/h) is intentionally a single small function
// (pulsesToKmh) so it's easy to reason about even though it isn't natively
// tested (ride/RideManager, which consumes the resulting km/h, is the
// natively-tested layer per docs/ARCHITECTURE.md's "no direct hardware
// calls inside the calculation functions" rule).
#pragma once

#include <Arduino.h>  // IRAM_ATTR

#include <cstdint>

namespace rd::sensor {

class SpeedSensor {
public:
    void begin();

    // Call periodically (e.g. every 200-500ms) from sensorTask. Computes
    // instantaneous speed from pulses accumulated since the previous call
    // and resets the pulse counter. Returns 0 km/h if no pulse has been
    // seen for sensor_cfg::SPEED_TIMEOUT_MS (wheel stopped/coasting to a
    // stop faster than the wheel can mechanically decelerate a full
    // rotation).
    float sampleSpeedKmh(uint32_t nowMs);

    uint32_t totalPulseCount() const { return totalPulses_; }

    static float pulsesToKmh(uint32_t pulses, uint32_t dtMs, float wheelCircumferenceMm);

private:
    static void IRAM_ATTR isrTrampoline();
    void IRAM_ATTR onPulseIsr();

    volatile uint32_t pulseCountSinceSample_ = 0;
    volatile uint32_t totalPulses_ = 0;
    volatile uint32_t lastPulseUs_ = 0;
    volatile uint32_t lastPulseMs_ = 0;

    uint32_t lastSampleMs_ = 0;

    static SpeedSensor* instance_;
};

}  // namespace rd::sensor
