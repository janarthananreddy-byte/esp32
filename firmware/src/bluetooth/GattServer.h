// GattServer — NimBLE GATT peripheral implementing every characteristic in
// docs/BLE_PROTOCOL.md with the exact UUIDs/properties (see BleUuids.h) and
// JSON shapes (see codecs/). Owns pairing/bonding (LE Secure Connections)
// and reconnection (resumes advertising on disconnect, §6).
//
// This class only does GATT plumbing + calls into codecs/ for
// (de)serialization; it does not own ride/settings/weather/etc. state --
// main.cpp wires notify*() calls from those modules' change events, and
// registers on*Write callbacks that forward decoded payloads back into the
// right module. Keeps GattServer itself free of business logic, matching
// docs/ARCHITECTURE.md's "cross-module communication goes through typed
// structs/callbacks" rule.
#pragma once

#include <NimBLEDevice.h>
#include <functional>

#include "codecs/BatteryCodec.h"
#include "codecs/MusicCodec.h"
#include "codecs/NavigationCodec.h"
#include "codecs/NotificationCodec.h"
#include "codecs/OtaCodec.h"
#include "codecs/RideDataCodec.h"
#include "codecs/SettingsCodec.h"
#include "codecs/WeatherCodec.h"

namespace rd::bluetooth {

class GattServer {
public:
    // Starts NimBLE, builds the service/characteristic table, configures
    // LE Secure Connections + bonding (Just Works, no I/O capability, per
    // docs/BLE_PROTOCOL.md §7), requests a 247-byte MTU, and starts
    // advertising as "RideDial-XXXX".
    void begin();

    // --- Device -> Phone: notify/read updates --------------------------------
    void notifyBattery(const rd::ble::codec::BatteryStatus& status);
    // Takes the already-encoded JSON (see bluetooth/codecs/RideDataCodec)
    // rather than a RideSnapshot, since assembling the full §3.3 payload
    // requires merging in battery/weather/music state GattServer doesn't
    // own -- the caller (main.cpp's bleTask) does that merge.
    void notifyRideData(const std::string& rideDataJson);
    void notifyMusicNowPlaying(const rd::ble::codec::NowPlaying& np);
    void notifyMusicCommand(rd::ble::codec::MusicCommandAction action, uint8_t volumeValue = 0);
    void notifySettings(const rd::ble::codec::SettingsData& settings);
    void notifyOtaEvent(const rd::ble::codec::OtaControlEvent& event);

    bool hasConnectedClient() const;

    // --- Phone -> Device: write callbacks -------------------------------------
    void onMusicWrite(std::function<void(const rd::ble::codec::NowPlaying&)> cb) { musicWriteCb_ = std::move(cb); }
    void onNavigationWrite(std::function<void(const rd::ble::codec::NavState&)> cb) { navWriteCb_ = std::move(cb); }
    // Raw JSON passthrough -- SettingsManager owns merge-by-key semantics
    // (bluetooth/codecs/SettingsCodec::decodeMergeSettings), so GattServer
    // doesn't need its own copy of the current settings to apply a partial
    // write correctly.
    void onSettingsWrite(std::function<void(const std::string&)> cb) { settingsWriteCb_ = std::move(cb); }
    void onWeatherWrite(std::function<void(const rd::ble::codec::WeatherData&)> cb) { weatherWriteCb_ = std::move(cb); }
    void onNotificationWrite(std::function<void(const rd::ble::codec::NotificationPayload&)> cb) {
        notificationWriteCb_ = std::move(cb);
    }
    void onOtaControlWrite(std::function<void(const rd::ble::codec::OtaControlRequest&)> cb) {
        otaControlWriteCb_ = std::move(cb);
    }
    void onOtaDataChunk(std::function<void(const uint8_t*, size_t)> cb) { otaDataChunkCb_ = std::move(cb); }

private:
    NimBLEServer* server_ = nullptr;
    NimBLECharacteristic* chDeviceInfo_ = nullptr;
    NimBLECharacteristic* chBattery_ = nullptr;
    NimBLECharacteristic* chRideData_ = nullptr;
    NimBLECharacteristic* chMusic_ = nullptr;
    NimBLECharacteristic* chNavigation_ = nullptr;
    NimBLECharacteristic* chSettings_ = nullptr;
    NimBLECharacteristic* chWeather_ = nullptr;
    NimBLECharacteristic* chNotifications_ = nullptr;
    NimBLECharacteristic* chOtaControl_ = nullptr;
    NimBLECharacteristic* chOtaData_ = nullptr;

    std::function<void(const rd::ble::codec::NowPlaying&)> musicWriteCb_;
    std::function<void(const rd::ble::codec::NavState&)> navWriteCb_;
    std::function<void(const std::string&)> settingsWriteCb_;
    std::function<void(const rd::ble::codec::WeatherData&)> weatherWriteCb_;
    std::function<void(const rd::ble::codec::NotificationPayload&)> notificationWriteCb_;
    std::function<void(const rd::ble::codec::OtaControlRequest&)> otaControlWriteCb_;
    std::function<void(const uint8_t*, size_t)> otaDataChunkCb_;

    static std::string buildDeviceName();

    // Friend callback classes need access to the write-dispatch callbacks
    // above; declared in the .cpp to keep NimBLE callback types out of
    // this header's public surface.
    friend class MusicCharCallbacks;
    friend class NavigationCharCallbacks;
    friend class SettingsCharCallbacks;
    friend class WeatherCharCallbacks;
    friend class NotificationsCharCallbacks;
    friend class OtaControlCharCallbacks;
    friend class OtaDataCharCallbacks;
    friend class ServerConnCallbacks;
};

}  // namespace rd::bluetooth
