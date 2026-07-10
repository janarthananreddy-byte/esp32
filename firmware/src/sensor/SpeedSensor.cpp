#include "SpeedSensor.h"

#include "../../include/config.h"
#include "../utils/Logger.h"

namespace rd::sensor {

SpeedSensor* SpeedSensor::instance_ = nullptr;

void SpeedSensor::begin() {
    instance_ = this;
    pinMode(pins::SPEED_SENSOR, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(pins::SPEED_SENSOR), isrTrampoline, FALLING);
    lastSampleMs_ = millis();
}

void IRAM_ATTR SpeedSensor::isrTrampoline() {
    if (instance_) instance_->onPulseIsr();
}

void IRAM_ATTR SpeedSensor::onPulseIsr() {
    const uint32_t nowUs = micros();
    // Debounce: reed switches bounce; a wheel can't physically complete
    // another rotation within sensor_cfg::DEBOUNCE_US, so treat closer
    // edges as noise.
    if (nowUs - lastPulseUs_ < sensor_cfg::DEBOUNCE_US) return;

    lastPulseUs_ = nowUs;
    lastPulseMs_ = millis();
    pulseCountSinceSample_++;
    totalPulses_++;
}

float SpeedSensor::pulsesToKmh(uint32_t pulses, uint32_t dtMs, float wheelCircumferenceMm) {
    if (dtMs == 0) return 0.0f;
    const float distanceMm = static_cast<float>(pulses) * wheelCircumferenceMm;
    const float distanceKm = distanceMm / 1'000'000.0f;
    const float dtHours = static_cast<float>(dtMs) / 3'600'000.0f;
    return distanceKm / dtHours;
}

float SpeedSensor::sampleSpeedKmh(uint32_t nowMs) {
    // Snapshot volatile state with interrupts briefly disabled so we don't
    // race the ISR mid-read.
    noInterrupts();
    const uint32_t pulses = pulseCountSinceSample_;
    const uint32_t lastPulseMs = lastPulseMs_;
    pulseCountSinceSample_ = 0;
    interrupts();

    const uint32_t dtMs = nowMs - lastSampleMs_;
    lastSampleMs_ = nowMs;

    if (nowMs - lastPulseMs > sensor_cfg::SPEED_TIMEOUT_MS) {
        return 0.0f;
    }

    return pulsesToKmh(pulses, dtMs, sensor_cfg::WHEEL_CIRCUMFERENCE_MM);
}

}  // namespace rd::sensor
