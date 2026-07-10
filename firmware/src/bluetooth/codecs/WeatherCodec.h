// Weather codec — docs/BLE_PROTOCOL.md §3.7. Write only, Phone->Device.
#pragma once

#include <cstdint>
#include <string>

namespace rd::ble::codec {

enum class WeatherCondition { Sunny, Cloudy, Rainy };

inline const char* weatherConditionToString(WeatherCondition c) {
    switch (c) {
        case WeatherCondition::Sunny: return "sunny";
        case WeatherCondition::Cloudy: return "cloudy";
        case WeatherCondition::Rainy: return "rainy";
    }
    return "sunny";
}

inline bool weatherConditionFromString(const std::string& s, WeatherCondition& out) {
    if (s == "sunny") { out = WeatherCondition::Sunny; return true; }
    if (s == "cloudy") { out = WeatherCondition::Cloudy; return true; }
    if (s == "rainy") { out = WeatherCondition::Rainy; return true; }
    return false;
}

struct WeatherData {
    int16_t temperature = 0;
    WeatherCondition condition = WeatherCondition::Sunny;
    // `icon` is documented as mirroring `condition` 1:1 (maps directly to
    // the three ring-screen weather glyphs); we still store it verbatim in
    // case a future icon set diverges from condition naming.
    std::string icon = "sun";
    uint8_t humidity = 0;
    uint16_t windKph = 0;
};

bool decodeWeather(const std::string& jsonText, WeatherData& out);

}  // namespace rd::ble::codec
