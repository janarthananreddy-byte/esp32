#include "WeatherCodec.h"

#include <ArduinoJson.h>

#include "../../utils/JsonHelpers.h"

namespace rd::ble::codec {

bool decodeWeather(const std::string& jsonText, WeatherData& out) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonText);
    if (err) return false;

    JsonVariantConst root = doc.as<JsonVariantConst>();

    char condBuf[16];
    if (!rd::json::getString(root, "condition", condBuf)) return false;
    WeatherCondition cond;
    if (!weatherConditionFromString(condBuf, cond)) return false;

    WeatherData result;
    result.condition = cond;

    int32_t temperature = 0;
    rd::json::getNumber(root, "temperature", temperature);
    result.temperature = static_cast<int16_t>(temperature);

    char iconBuf[16];
    result.icon = rd::json::getString(root, "icon", iconBuf) ? std::string(iconBuf)
                                                               : std::string(weatherConditionToString(cond));

    uint32_t humidity = 0;
    if (rd::json::getNumber(root, "humidity", humidity)) result.humidity = static_cast<uint8_t>(humidity);

    uint32_t windKph = 0;
    if (rd::json::getNumber(root, "windKph", windKph)) result.windKph = static_cast<uint16_t>(windKph);

    out = result;
    return true;
}

}  // namespace rd::ble::codec
