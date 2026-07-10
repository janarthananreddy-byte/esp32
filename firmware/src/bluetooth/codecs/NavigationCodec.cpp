#include "NavigationCodec.h"

#include <ArduinoJson.h>

#include "../../utils/JsonHelpers.h"

namespace rd::ble::codec {

bool decodeNavigation(const std::string& jsonText, NavState& out) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonText);
    if (err) return false;

    JsonVariantConst root = doc.as<JsonVariantConst>();
    NavState result = out;

    bool active = result.active;
    if (!rd::json::getBool(root, "active", active)) {
        // "active" is the one required field; reject if absent/malformed.
        return false;
    }
    result.active = active;

    if (result.active) {
        char buf[64];
        if (rd::json::getString(root, "nextTurn", buf)) {
            NavTurn turn;
            if (navTurnFromString(buf, turn)) result.nextTurn = turn;
        }
        uint32_t distanceM = result.distanceM;
        if (rd::json::getNumber(root, "distanceM", distanceM)) result.distanceM = distanceM;
        if (rd::json::getString(root, "street", buf)) result.street = buf;
        if (rd::json::getString(root, "eta", buf)) result.eta = buf;
        uint32_t etaMinutes = result.etaMinutes;
        if (rd::json::getNumber(root, "etaMinutes", etaMinutes)) result.etaMinutes = etaMinutes;
    }

    out = result;
    return true;
}

}  // namespace rd::ble::codec
