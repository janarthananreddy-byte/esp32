#include "RideHistoryStore.h"

#include <ArduinoJson.h>
#include <LittleFS.h>

#include "../utils/Logger.h"

namespace rd::storage {

bool RideHistoryStore::begin() {
    began_ = LittleFS.begin(/*formatOnFail=*/true);
    if (!began_) {
        RD_LOGE("RideHistoryStore", "LittleFS mount failed");
        return false;
    }
    if (!LittleFS.exists(PATH)) {
        File f = LittleFS.open(PATH, "w");
        if (f) f.close();
    }
    return true;
}

bool RideHistoryStore::append(const rd::ride::RideSummary& summary) {
    if (!began_) return false;

    File f = LittleFS.open(PATH, "a");
    if (!f) {
        RD_LOGE("RideHistoryStore", "failed to open %s for append", PATH);
        return false;
    }

    JsonDocument doc;
    doc["date"] = summary.startEpoch;
    doc["distanceKm"] = summary.distanceKm;
    doc["avgSpeedKmh"] = summary.avgSpeedKmh;
    doc["maxSpeedKmh"] = summary.maxSpeedKmh;
    doc["durationSec"] = summary.durationSec;
    doc["calories"] = summary.calories;

    serializeJson(doc, f);
    f.print('\n');
    f.close();
    return true;
}

size_t RideHistoryStore::forEach(const std::function<void(const rd::ride::RideSummary&)>& cb) {
    if (!began_) return 0;

    File f = LittleFS.open(PATH, "r");
    if (!f) return 0;

    size_t count = 0;
    while (f.available()) {
        String line = f.readStringUntil('\n');
        if (line.length() == 0) continue;

        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, line);
        if (err) {
            RD_LOGW("RideHistoryStore", "skipping malformed history line: %s", err.c_str());
            continue;
        }

        rd::ride::RideSummary summary;
        summary.startEpoch = doc["date"] | 0;
        summary.distanceKm = doc["distanceKm"] | 0.0f;
        summary.avgSpeedKmh = doc["avgSpeedKmh"] | 0.0f;
        summary.maxSpeedKmh = doc["maxSpeedKmh"] | 0.0f;
        summary.durationSec = doc["durationSec"] | 0;
        summary.calories = doc["calories"] | 0;

        cb(summary);
        count++;
    }
    f.close();
    return count;
}

size_t RideHistoryStore::sizeBytes() const {
    if (!began_) return 0;
    File f = LittleFS.open(PATH, "r");
    if (!f) return 0;
    size_t sz = f.size();
    f.close();
    return sz;
}

void RideHistoryStore::clear() {
    if (!began_) return;
    LittleFS.remove(PATH);
    File f = LittleFS.open(PATH, "w");
    if (f) f.close();
}

}  // namespace rd::storage
