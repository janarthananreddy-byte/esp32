// GpsDriver — optional GPS/NMEA driver behind features::GPS_ENABLED
// (include/config.h). Reads NMEA lines off UART1 (docs/WIRING.md: TX
// GPIO17 / RX GPIO18, 9600-38400 baud) and exposes the latest fix via the
// ISpeedSource interface so main.cpp can wire it into RideManager exactly
// like sensor/SpeedSensor.
//
// Device-only (HardwareSerial); not compiled under `native`.
#pragma once

#include <HardwareSerial.h>

#include "NmeaParser.h"
#include "SpeedSource.h"

namespace rd::gps {

class GpsDriver : public ISpeedSource {
public:
    // `baud` matches whatever the connected GPS module is configured for
    // (default 9600 is the common NMEA power-on default).
    void begin(uint32_t baud = 9600);

    // Call frequently (e.g. every sensorTask tick); drains any complete
    // lines currently buffered in the UART FIFO and updates the latest fix.
    void poll();

    float sampleSpeedKmh(uint32_t nowMs) override;
    bool hasSignal() const override;

private:
    HardwareSerial serial_{1};  // UART1
    GpsFix lastFix_;
    uint32_t lastFixMs_ = 0;
    std::string lineBuffer_;

    static constexpr uint32_t kFixStaleMs = 5000;
};

}  // namespace rd::gps
