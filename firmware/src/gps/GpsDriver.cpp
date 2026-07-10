#include "GpsDriver.h"

#include "../../include/config.h"
#include "../utils/Logger.h"

namespace rd::gps {

void GpsDriver::begin(uint32_t baud) {
    serial_.begin(baud, SERIAL_8N1, pins::GPS_UART_RX, pins::GPS_UART_TX);
    lineBuffer_.reserve(96);
}

void GpsDriver::poll() {
    while (serial_.available() > 0) {
        const char c = static_cast<char>(serial_.read());
        if (c == '\n') {
            if (!lineBuffer_.empty()) {
                GpsFix fix;
                if (parseNmeaSentence(lineBuffer_, fix) && fix.valid) {
                    lastFix_ = fix;
                    lastFixMs_ = millis();
                }
                lineBuffer_.clear();
            }
        } else if (c != '\r') {
            lineBuffer_ += c;
            if (lineBuffer_.size() > 120) {
                // Runaway line (noise/framing error) -- drop it.
                lineBuffer_.clear();
            }
        }
    }
}

float GpsDriver::sampleSpeedKmh(uint32_t nowMs) {
    if (!hasSignal()) return 0.0f;
    (void)nowMs;
    return lastFix_.speedKmh;
}

bool GpsDriver::hasSignal() const {
    return lastFix_.valid && (millis() - lastFixMs_) < kFixStaleMs;
}

}  // namespace rd::gps
