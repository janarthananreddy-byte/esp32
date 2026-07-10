// Settings codec — docs/BLE_PROTOCOL.md §3.6. Bidirectional, device is
// source of truth. The app writes a partial or full object; firmware
// merges by key (decodeMergeSettings) and notifies the FULL object back
// (encodeSettings) so all connected clients stay in sync.
//
// `notificationTypesEnabled` is the "extended settings object" the
// protocol doc points to as living in this file (see
// docs/BLE_PROTOCOL.md §3.8) — it toggles which docs/BLE_PROTOCOL.md §3.8
// notification types are surfaced on-device.
#pragma once

#include <array>
#include <cstdint>
#include <string>

#include "../../ride/RideTypes.h"
#include "NotificationCodec.h"

namespace rd::ble::codec {

enum class ClockFormat { H24, H12 };
enum class NightMode { Auto, On, Off };

struct SettingsData {
    std::string theme = "dark";
    uint8_t brightness = 80;                 // 0-100 %
    rd::ride::UnitSystem units = rd::ride::UnitSystem::Metric;
    ClockFormat clockFormat = ClockFormat::H24;
    uint16_t autoSleepSec = 30;
    uint16_t screenTimeoutSec = 60;
    std::string accentColor = "#4cc38a";
    NightMode nightMode = NightMode::Auto;
    bool bluetoothEnabled = true;

    // Extended field: index by NotificationType, true = enabled. All on by default.
    std::array<bool, NOTIFICATION_TYPE_COUNT> notificationTypesEnabled = {
        true, true, true, true, true, true, true};
};

inline const char* clockFormatToString(ClockFormat f) { return f == ClockFormat::H24 ? "24h" : "12h"; }
inline bool clockFormatFromString(const std::string& s, ClockFormat& out) {
    if (s == "24h") { out = ClockFormat::H24; return true; }
    if (s == "12h") { out = ClockFormat::H12; return true; }
    return false;
}

inline const char* nightModeToString(NightMode m) {
    switch (m) {
        case NightMode::Auto: return "auto";
        case NightMode::On: return "on";
        case NightMode::Off: return "off";
    }
    return "auto";
}
inline bool nightModeFromString(const std::string& s, NightMode& out) {
    if (s == "auto") { out = NightMode::Auto; return true; }
    if (s == "on") { out = NightMode::On; return true; }
    if (s == "off") { out = NightMode::Off; return true; }
    return false;
}

// Full-object encode, used both for Read responses and post-merge Notify.
std::string encodeSettings(const SettingsData& s);

// Applies only the keys present in `jsonText` onto `inOut` (merge-by-key
// semantics per §3.6). Returns true if the JSON parsed and at least the
// document itself was a valid object (even a `{}` write is accepted as a
// no-op merge); returns false only on malformed JSON per §5.
bool decodeMergeSettings(const std::string& jsonText, SettingsData& inOut);

}  // namespace rd::ble::codec
