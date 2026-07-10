// Battery codec — docs/BLE_PROTOCOL.md §3.2. Read + Notify, Device->Phone
// only (no writes accepted on this characteristic).
#pragma once

#include <cstdint>
#include <string>

namespace rd::ble::codec {

struct BatteryStatus {
    uint8_t level = 0;        // 0-100 %
    bool charging = false;
    uint16_t voltageMv = 0;
    bool lowBattery = false;
};

// {"level":82,"charging":false,"voltageMv":3980,"lowBattery":false}
std::string encodeBattery(const BatteryStatus& status);

}  // namespace rd::ble::codec
