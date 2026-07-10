#include "PrefsStore.h"

#include "../utils/Logger.h"

namespace rd::storage {

namespace {
constexpr const char* NS = "ridedial";
constexpr const char* KEY_SETTINGS_JSON = "settings";
constexpr const char* KEY_ODOMETER_KM = "odometerKm";
constexpr const char* KEY_LAST_RIDE = "lastRide";  // packed binary blob, see below
}  // namespace

// Packed layout for KEY_LAST_RIDE — Preferences has no struct API, so we
// store RideSummary as a fixed-size binary blob (all POD fields).
struct PackedRideSummary {
    uint32_t startEpoch;
    float distanceKm;
    float avgSpeedKmh;
    float maxSpeedKmh;
    uint32_t durationSec;
    uint32_t calories;
};

bool PrefsStore::begin() {
    began_ = prefs_.begin(NS, /*readOnly=*/false);
    if (!began_) {
        RD_LOGE("PrefsStore", "failed to open NVS namespace '%s'", NS);
    }
    return began_;
}

bool PrefsStore::loadSettings(rd::ble::codec::SettingsData& out) {
    if (!began_) return false;
    String json = prefs_.getString(KEY_SETTINGS_JSON, "");
    if (json.length() == 0) return false;
    return rd::ble::codec::decodeMergeSettings(std::string(json.c_str()), out);
}

void PrefsStore::saveSettings(const rd::ble::codec::SettingsData& settings) {
    if (!began_) return;
    std::string json = rd::ble::codec::encodeSettings(settings);
    prefs_.putString(KEY_SETTINGS_JSON, json.c_str());
}

float PrefsStore::loadOdometerKm() {
    if (!began_) return 0.0f;
    return prefs_.getFloat(KEY_ODOMETER_KM, 0.0f);
}

void PrefsStore::saveOdometerKm(float km) {
    if (!began_) return;
    prefs_.putFloat(KEY_ODOMETER_KM, km);
}

void PrefsStore::addToOdometer(float deltaKm) {
    if (deltaKm <= 0.0f) return;
    saveOdometerKm(loadOdometerKm() + deltaKm);
}

bool PrefsStore::loadLastRide(rd::ride::RideSummary& out) {
    if (!began_) return false;
    PackedRideSummary packed{};
    size_t n = prefs_.getBytes(KEY_LAST_RIDE, &packed, sizeof(packed));
    if (n != sizeof(packed)) return false;

    out.startEpoch = packed.startEpoch;
    out.distanceKm = packed.distanceKm;
    out.avgSpeedKmh = packed.avgSpeedKmh;
    out.maxSpeedKmh = packed.maxSpeedKmh;
    out.durationSec = packed.durationSec;
    out.calories = packed.calories;
    return true;
}

void PrefsStore::saveLastRide(const rd::ride::RideSummary& summary) {
    if (!began_) return;
    PackedRideSummary packed{summary.startEpoch,  summary.distanceKm,  summary.avgSpeedKmh,
                              summary.maxSpeedKmh, summary.durationSec, summary.calories};
    prefs_.putBytes(KEY_LAST_RIDE, &packed, sizeof(packed));
}

}  // namespace rd::storage
