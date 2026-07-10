#include "NotificationCodec.h"

#include <ArduinoJson.h>

#include "../../utils/JsonHelpers.h"

namespace rd::ble::codec {

bool decodeNotification(const std::string& jsonText, NotificationPayload& out) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonText);
    if (err) return false;

    JsonVariantConst root = doc.as<JsonVariantConst>();

    char typeBuf[32];
    if (!rd::json::getString(root, "type", typeBuf)) return false;
    NotificationType type;
    if (!notificationTypeFromString(typeBuf, type)) return false;

    NotificationPayload result;
    result.type = type;

    char textBuf[160];
    if (rd::json::getString(root, "title", textBuf)) result.title = textBuf;
    if (rd::json::getString(root, "body", textBuf)) result.body = textBuf;
    int32_t id = 0;
    rd::json::getNumber(root, "id", id);
    result.id = id;

    out = result;
    return true;
}

}  // namespace rd::ble::codec
