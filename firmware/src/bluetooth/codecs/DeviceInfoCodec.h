// Device Info codec — docs/BLE_PROTOCOL.md §3.1. Read-only, so this codec
// only ever encodes (firmware -> phone); there is no decode direction.
#pragma once

#include <cstdint>
#include <string>

namespace rd::ble::codec {

struct DeviceInfo {
    std::string model;
    std::string firmware;
    std::string hardware;
    std::string serial;
    int protocolVersion = 1;
};

// Produces compact JSON: {"model":"...","firmware":"...","hardware":"...","serial":"...","protocolVersion":1}
std::string encodeDeviceInfo(const DeviceInfo& info);

}  // namespace rd::ble::codec
