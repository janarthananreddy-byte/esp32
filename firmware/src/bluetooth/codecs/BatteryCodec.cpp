#include "BatteryCodec.h"

#include <ArduinoJson.h>

namespace rd::ble::codec {

std::string encodeBattery(const BatteryStatus& status) {
    JsonDocument doc;
    doc["level"] = status.level;
    doc["charging"] = status.charging;
    doc["voltageMv"] = status.voltageMv;
    doc["lowBattery"] = status.lowBattery;

    std::string out;
    serializeJson(doc, out);
    return out;
}

}  // namespace rd::ble::codec
