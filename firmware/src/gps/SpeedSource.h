// Common interface so ride/RideManager (via main.cpp's sensorTask) can
// consume speed from either the wheel sensor (sensor/SpeedSensor) or GPS
// (gps/GpsDriver) without caring which. docs/ARCHITECTURE.md: "gps/
// optional GPS module driver ... with a clean interface so ride/ can use
// either GPS-derived or sensor-derived speed."
#pragma once

#include <cstdint>

namespace rd::gps {

class ISpeedSource {
public:
    virtual ~ISpeedSource() = default;

    // Returns the current best-known speed in km/h. Implementations decide
    // their own internal sampling/smoothing; this is called once per
    // sensorTask tick.
    virtual float sampleSpeedKmh(uint32_t nowMs) = 0;

    // True if this source currently has usable data (e.g. GPS fix
    // acquired, or a wheel pulse seen recently). main.cpp uses this to
    // decide whether to fall back from GPS to the wheel sensor.
    virtual bool hasSignal() const = 0;
};

}  // namespace rd::gps
