#include "OtaCodec.h"

#include <ArduinoJson.h>

#include "../../utils/JsonHelpers.h"

namespace rd::ble::codec {

bool decodeOtaControl(const std::string& jsonText, OtaControlRequest& out) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonText);
    if (err) return false;

    JsonVariantConst root = doc.as<JsonVariantConst>();

    char actionBuf[16];
    if (!rd::json::getString(root, "action", actionBuf)) return false;

    OtaControlRequest result;
    std::string action = actionBuf;
    if (action == "begin") {
        result.action = OtaAction::Begin;
        uint32_t sizeBytes = 0;
        if (!rd::json::getNumber(root, "sizeBytes", sizeBytes)) return false;
        result.sizeBytes = sizeBytes;
        char strBuf[80];
        if (!rd::json::getString(root, "sha256", strBuf)) return false;
        result.sha256 = strBuf;
        if (!rd::json::getString(root, "version", strBuf)) return false;
        result.version = strBuf;
    } else if (action == "abort") {
        result.action = OtaAction::Abort;
    } else if (action == "commit") {
        result.action = OtaAction::Commit;
    } else {
        return false;
    }

    out = result;
    return true;
}

std::string encodeOtaEvent(const OtaControlEvent& event) {
    JsonDocument doc;
    switch (event.status) {
        case OtaStatus::Receiving:
            doc["status"] = "receiving";
            doc["progressPct"] = event.progressPct;
            break;
        case OtaStatus::Verifying:
            doc["status"] = "verifying";
            break;
        case OtaStatus::Success:
            doc["status"] = "success";
            doc["version"] = event.version;
            break;
        case OtaStatus::Error:
            doc["status"] = "error";
            doc["code"] = event.errorCode;
            break;
    }

    std::string out;
    serializeJson(doc, out);
    return out;
}

}  // namespace rd::ble::codec
