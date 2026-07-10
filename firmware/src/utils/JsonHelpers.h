// Small ArduinoJson convenience helpers shared by the bluetooth/codecs/
// layer. Keeps codec .cpp files focused on field mapping instead of
// repeating "does the key exist and is it the right type" boilerplate.
#pragma once

#include <ArduinoJson.h>

namespace rd::json {

// Reads a string field into `out` (a fixed buffer) only if present and of
// string type; leaves `out` untouched otherwise so callers can pre-seed
// defaults. Returns true if the field was applied.
template <size_t N>
inline bool getString(JsonVariantConst obj, const char* key, char (&out)[N]) {
    JsonVariantConst v = obj[key];
    if (v.isNull() || !v.is<const char*>()) return false;
    const char* s = v.as<const char*>();
    std::snprintf(out, N, "%s", s ? s : "");
    return true;
}

template <typename T>
inline bool getNumber(JsonVariantConst obj, const char* key, T& out) {
    JsonVariantConst v = obj[key];
    if (v.isNull() || !v.is<T>()) return false;
    out = v.as<T>();
    return true;
}

inline bool getBool(JsonVariantConst obj, const char* key, bool& out) {
    JsonVariantConst v = obj[key];
    if (v.isNull() || !v.is<bool>()) return false;
    out = v.as<bool>();
    return true;
}

// True if the key is present (and non-null) in the object. Used to
// distinguish "field absent" from "field explicitly null" per
// BLE_PROTOCOL.md §5: "Apps must treat any missing/absent field as
// unknown, not zero". Avoids ArduinoJson v7's deprecated containsKey().
inline bool hasKey(JsonVariantConst obj, const char* key) {
    return !obj[key].isNull();
}

}  // namespace rd::json
