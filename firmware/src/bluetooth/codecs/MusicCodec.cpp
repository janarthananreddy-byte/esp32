#include "MusicCodec.h"

#include <ArduinoJson.h>

#include "../../utils/JsonHelpers.h"

namespace rd::ble::codec {

std::string encodeNowPlaying(const NowPlaying& np) {
    JsonDocument doc;
    doc["type"] = "nowPlaying";
    doc["track"] = np.track;
    doc["artist"] = np.artist;
    doc["album"] = np.album;
    doc["isPlaying"] = np.isPlaying;
    doc["volume"] = np.volume;
    doc["source"] = np.source;

    std::string out;
    serializeJson(doc, out);
    return out;
}

bool decodeNowPlaying(const std::string& jsonText, NowPlaying& out) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonText);
    if (err) return false;

    JsonVariantConst root = doc.as<JsonVariantConst>();
    JsonVariantConst typeField = root["type"];
    if (!typeField.isNull() && typeField.is<const char*>()) {
        std::string t = typeField.as<const char*>();
        if (t != "nowPlaying") return false;
    }

    NowPlaying result = out;  // start from existing state, apply only present fields
    char buf[128];
    if (rd::json::getString(root, "track", buf)) result.track = buf;
    if (rd::json::getString(root, "artist", buf)) result.artist = buf;
    if (rd::json::getString(root, "album", buf)) result.album = buf;
    rd::json::getBool(root, "isPlaying", result.isPlaying);
    uint32_t vol = result.volume;
    if (rd::json::getNumber(root, "volume", vol)) result.volume = static_cast<uint8_t>(vol);
    if (rd::json::getString(root, "source", buf)) result.source = buf;

    out = result;
    return true;
}

std::string encodeMusicCommand(MusicCommandAction action, uint8_t volumeValue) {
    JsonDocument doc;
    doc["type"] = "command";
    doc["action"] = musicCommandActionToString(action);
    if (action == MusicCommandAction::Volume) {
        doc["value"] = volumeValue;
    }

    std::string out;
    serializeJson(doc, out);
    return out;
}

}  // namespace rd::ble::codec
