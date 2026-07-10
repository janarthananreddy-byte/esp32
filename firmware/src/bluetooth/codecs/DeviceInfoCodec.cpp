#include "DeviceInfoCodec.h"

#include <ArduinoJson.h>

namespace rd::ble::codec {

std::string encodeDeviceInfo(const DeviceInfo& info) {
    JsonDocument doc;
    doc["model"] = info.model;
    doc["firmware"] = info.firmware;
    doc["hardware"] = info.hardware;
    doc["serial"] = info.serial;
    doc["protocolVersion"] = info.protocolVersion;

    std::string out;
    serializeJson(doc, out);
    return out;
}

}  // namespace rd::ble::codec
