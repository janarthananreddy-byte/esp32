// Preferences (NVS)-backed storage: settings blob, odometer, last-ride
// cache. Thin wrapper so settings/SettingsManager and ride/ callers in
// main.cpp don't touch the ESP32 Preferences API directly.
//
// Device-only (depends on <Preferences.h> from the ESP32 Arduino core);
// not compiled under the `native` test env.
#pragma once

#include <Preferences.h>

#include "../bluetooth/codecs/SettingsCodec.h"
#include "../ride/RideTypes.h"

namespace rd::storage {

class PrefsStore {
public:
    // Opens the "ridedial" NVS namespace. Call once from setup().
    bool begin();

    // Settings — stored as the same compact JSON the BLE Settings
    // characteristic uses, so encode/decode logic lives in one place
    // (bluetooth/codecs/SettingsCodec).
    bool loadSettings(rd::ble::codec::SettingsData& out);
    void saveSettings(const rd::ble::codec::SettingsData& settings);

    // Lifetime odometer, accumulated across rides.
    float loadOdometerKm();
    void saveOdometerKm(float km);
    void addToOdometer(float deltaKm);

    // Cache of the most recently completed ride, used to seed the Start
    // screen's "LAST · {distance} · {avg}" summary (docs/DESIGN_SPEC.md #2)
    // without re-reading the full history log.
    bool loadLastRide(rd::ride::RideSummary& out);
    void saveLastRide(const rd::ride::RideSummary& summary);

private:
    Preferences prefs_;
    bool began_ = false;
};

}  // namespace rd::storage
