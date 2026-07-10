// GATT UUIDs — must match docs/BLE_PROTOCOL.md §2 EXACTLY. Mobile apps are
// coded against these UUIDs concurrently; do not change without updating
// the protocol doc first (see docs/FUTURE_EXTENSIONS.md "Adding a new BLE
// characteristic").
#pragma once

namespace rd::ble::uuid {

constexpr const char* SERVICE           = "8e400000-f315-4f60-9fb8-524944454449";
constexpr const char* DEVICE_INFO       = "8e400001-f315-4f60-9fb8-524944454449";  // Read
constexpr const char* BATTERY           = "8e400002-f315-4f60-9fb8-524944454449";  // Read, Notify
constexpr const char* RIDE_DATA         = "8e400003-f315-4f60-9fb8-524944454449";  // Notify
constexpr const char* MUSIC_CONTROL     = "8e400004-f315-4f60-9fb8-524944454449";  // Read, Write, Notify
constexpr const char* NAVIGATION        = "8e400005-f315-4f60-9fb8-524944454449";  // Write
constexpr const char* SETTINGS          = "8e400006-f315-4f60-9fb8-524944454449";  // Read, Write, Notify
constexpr const char* WEATHER           = "8e400007-f315-4f60-9fb8-524944454449";  // Write
constexpr const char* NOTIFICATIONS     = "8e400008-f315-4f60-9fb8-524944454449";  // Write
constexpr const char* OTA_CONTROL       = "8e400009-f315-4f60-9fb8-524944454449";  // Write, Notify
constexpr const char* OTA_DATA          = "8e40000a-f315-4f60-9fb8-524944454449";  // Write No Response

}  // namespace rd::ble::uuid
