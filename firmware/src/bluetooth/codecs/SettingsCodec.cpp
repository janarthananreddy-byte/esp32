#include "SettingsCodec.h"

#include <ArduinoJson.h>

#include "../../utils/JsonHelpers.h"

namespace rd::ble::codec {

std::string encodeSettings(const SettingsData& s) {
    JsonDocument doc;
    doc["theme"] = s.theme;
    doc["brightness"] = s.brightness;
    doc["units"] = rd::ride::unitSystemToString(s.units);
    doc["clockFormat"] = clockFormatToString(s.clockFormat);
    doc["autoSleepSec"] = s.autoSleepSec;
    doc["screenTimeoutSec"] = s.screenTimeoutSec;
    doc["accentColor"] = s.accentColor;
    doc["nightMode"] = nightModeToString(s.nightMode);
    doc["bluetoothEnabled"] = s.bluetoothEnabled;

    JsonArray types = doc["notificationTypesEnabled"].to<JsonArray>();
    for (size_t i = 0; i < NOTIFICATION_TYPE_COUNT; i++) {
        if (s.notificationTypesEnabled[i]) {
            types.add(notificationTypeToString(static_cast<NotificationType>(i)));
        }
    }

    std::string out;
    serializeJson(doc, out);
    return out;
}

bool decodeMergeSettings(const std::string& jsonText, SettingsData& inOut) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonText);
    if (err) return false;
    if (!doc.is<JsonObjectConst>()) return false;

    JsonObjectConst root = doc.as<JsonObjectConst>();

    char strBuf[32];
    if (rd::json::getString(root, "theme", strBuf)) inOut.theme = strBuf;

    uint32_t brightness = inOut.brightness;
    if (rd::json::getNumber(root, "brightness", brightness)) {
        inOut.brightness = static_cast<uint8_t>(brightness > 100 ? 100 : brightness);
    }

    if (rd::json::getString(root, "units", strBuf)) {
        std::string v = strBuf;
        if (v == "metric") inOut.units = rd::ride::UnitSystem::Metric;
        else if (v == "imperial") inOut.units = rd::ride::UnitSystem::Imperial;
    }

    if (rd::json::getString(root, "clockFormat", strBuf)) {
        ClockFormat f;
        if (clockFormatFromString(strBuf, f)) inOut.clockFormat = f;
    }

    uint32_t u32 = inOut.autoSleepSec;
    if (rd::json::getNumber(root, "autoSleepSec", u32)) inOut.autoSleepSec = static_cast<uint16_t>(u32);
    u32 = inOut.screenTimeoutSec;
    if (rd::json::getNumber(root, "screenTimeoutSec", u32)) inOut.screenTimeoutSec = static_cast<uint16_t>(u32);

    if (rd::json::getString(root, "accentColor", strBuf)) inOut.accentColor = strBuf;

    if (rd::json::getString(root, "nightMode", strBuf)) {
        NightMode m;
        if (nightModeFromString(strBuf, m)) inOut.nightMode = m;
    }

    rd::json::getBool(root, "bluetoothEnabled", inOut.bluetoothEnabled);

    JsonVariantConst typesField = root["notificationTypesEnabled"];
    if (typesField.is<JsonArrayConst>()) {
        std::array<bool, NOTIFICATION_TYPE_COUNT> updated{};  // all false, then set enabled ones
        for (JsonVariantConst v : typesField.as<JsonArrayConst>()) {
            if (!v.is<const char*>()) continue;
            NotificationType t;
            if (notificationTypeFromString(v.as<const char*>(), t)) {
                updated[static_cast<size_t>(t)] = true;
            }
        }
        inOut.notificationTypesEnabled = updated;
    }

    return true;
}

}  // namespace rd::ble::codec
