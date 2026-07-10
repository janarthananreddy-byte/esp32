#include "GattServer.h"

#include <cstdio>
#include <esp_mac.h>

#include "../../include/config.h"
#include "../utils/Logger.h"
#include "BleUuids.h"

namespace rd::bluetooth {

namespace {
constexpr const char* TAG = "GattServer";

// Applies the JSON-write-drop-on-malformed policy from
// docs/BLE_PROTOCOL.md §5 uniformly: decode, and only invoke the callback
// (and thus touch any module state) if it parsed successfully.
template <typename Decoded, typename DecodeFn, typename Cb>
void handleJsonWrite(NimBLECharacteristic* ch, DecodeFn decode, const Cb& cb, const char* label) {
    Decoded out{};
    const std::string raw = ch->getValue();
    if (decode(raw, out)) {
        if (cb) cb(out);
    } else {
        RD_LOGW(TAG, "dropped malformed %s write", label);
    }
}
}  // namespace

// ===========================================================================
// NimBLECharacteristicCallbacks subclasses -- one per writable
// characteristic. Each just decodes via the matching codec and forwards to
// GattServer's registered std::function callback.
// ===========================================================================

class MusicCharCallbacks : public NimBLECharacteristicCallbacks {
public:
    explicit MusicCharCallbacks(GattServer* owner) : owner_(owner) {}
    void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& /*connInfo*/) override {
        handleJsonWrite<rd::ble::codec::NowPlaying>(ch, rd::ble::codec::decodeNowPlaying, owner_->musicWriteCb_,
                                                     "Music Control");
    }
    void onRead(NimBLECharacteristic* ch, NimBLEConnInfo& /*connInfo*/) override {
        // Value is kept current via notifyMusicNowPlaying()'s setValue(), so
        // a Read just returns whatever was last set -- nothing to do here.
        (void)ch;
    }

private:
    GattServer* owner_;
};

class NavigationCharCallbacks : public NimBLECharacteristicCallbacks {
public:
    explicit NavigationCharCallbacks(GattServer* owner) : owner_(owner) {}
    void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& /*connInfo*/) override {
        handleJsonWrite<rd::ble::codec::NavState>(ch, rd::ble::codec::decodeNavigation, owner_->navWriteCb_,
                                                   "Navigation");
    }

private:
    GattServer* owner_;
};

class SettingsCharCallbacks : public NimBLECharacteristicCallbacks {
public:
    explicit SettingsCharCallbacks(GattServer* owner) : owner_(owner) {}
    void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& /*connInfo*/) override {
        // Raw passthrough -- SettingsManager does the merge-by-key decode
        // itself (it needs the *current* settings as the merge base, which
        // GattServer doesn't track).
        if (owner_->settingsWriteCb_) owner_->settingsWriteCb_(ch->getValue());
    }

private:
    GattServer* owner_;
};

class WeatherCharCallbacks : public NimBLECharacteristicCallbacks {
public:
    explicit WeatherCharCallbacks(GattServer* owner) : owner_(owner) {}
    void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& /*connInfo*/) override {
        handleJsonWrite<rd::ble::codec::WeatherData>(ch, rd::ble::codec::decodeWeather, owner_->weatherWriteCb_,
                                                      "Weather");
    }

private:
    GattServer* owner_;
};

class NotificationsCharCallbacks : public NimBLECharacteristicCallbacks {
public:
    explicit NotificationsCharCallbacks(GattServer* owner) : owner_(owner) {}
    void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& /*connInfo*/) override {
        handleJsonWrite<rd::ble::codec::NotificationPayload>(ch, rd::ble::codec::decodeNotification,
                                                               owner_->notificationWriteCb_, "Notifications");
    }

private:
    GattServer* owner_;
};

class OtaControlCharCallbacks : public NimBLECharacteristicCallbacks {
public:
    explicit OtaControlCharCallbacks(GattServer* owner) : owner_(owner) {}
    void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& /*connInfo*/) override {
        handleJsonWrite<rd::ble::codec::OtaControlRequest>(ch, rd::ble::codec::decodeOtaControl,
                                                             owner_->otaControlWriteCb_, "OTA Control");
    }

private:
    GattServer* owner_;
};

class OtaDataCharCallbacks : public NimBLECharacteristicCallbacks {
public:
    explicit OtaDataCharCallbacks(GattServer* owner) : owner_(owner) {}
    void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& /*connInfo*/) override {
        if (!owner_->otaDataChunkCb_) return;
        const std::string& raw = ch->getValue();
        owner_->otaDataChunkCb_(reinterpret_cast<const uint8_t*>(raw.data()), raw.size());
    }

private:
    GattServer* owner_;
};

class ServerConnCallbacks : public NimBLEServerCallbacks {
public:
    void onConnect(NimBLEServer* server, NimBLEConnInfo& connInfo) override {
        RD_LOGI(TAG, "central connected");
        (void)server;
        (void)connInfo;
    }
    void onDisconnect(NimBLEServer* server, NimBLEConnInfo& connInfo, int reason) override {
        RD_LOGI(TAG, "central disconnected (reason %d), resuming advertising", reason);
        (void)connInfo;
        // §6 Reconnection: resume advertising with the same identity so
        // the OS-level bond allows silent reconnect.
        server->startAdvertising();
    }
};

// ===========================================================================
// GattServer
// ===========================================================================

std::string GattServer::buildDeviceName() {
    uint8_t mac[6] = {0};
    esp_read_mac(mac, ESP_MAC_BT);
    char buf[24];
    std::snprintf(buf, sizeof(buf), "RideDial-%02X%02X", mac[4], mac[5]);
    return std::string(buf);
}

void GattServer::begin() {
    const std::string deviceName = buildDeviceName();
    RD_LOGI(TAG, "starting NimBLE as '%s'", deviceName.c_str());

    NimBLEDevice::init(deviceName);
    NimBLEDevice::setMTU(247);

    // §7 Security: LE Secure Connections + bonding, Just Works (no I/O
    // capability on this device -- single button, no display keyboard).
    NimBLEDevice::setSecurityAuth(/*bonding=*/true, /*mitm=*/true, /*sc=*/true);
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);

    server_ = NimBLEDevice::createServer();
    server_->setCallbacks(new ServerConnCallbacks());

    NimBLEService* service = server_->createService(uuid::SERVICE);

    chDeviceInfo_ = service->createCharacteristic(uuid::DEVICE_INFO, NIMBLE_PROPERTY::READ);
    chBattery_ = service->createCharacteristic(uuid::BATTERY, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
    chRideData_ = service->createCharacteristic(uuid::RIDE_DATA, NIMBLE_PROPERTY::NOTIFY);
    chMusic_ = service->createCharacteristic(
        uuid::MUSIC_CONTROL, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::NOTIFY);
    chNavigation_ = service->createCharacteristic(uuid::NAVIGATION, NIMBLE_PROPERTY::WRITE);
    chSettings_ = service->createCharacteristic(
        uuid::SETTINGS, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::NOTIFY);
    chWeather_ = service->createCharacteristic(uuid::WEATHER, NIMBLE_PROPERTY::WRITE);
    chNotifications_ = service->createCharacteristic(uuid::NOTIFICATIONS, NIMBLE_PROPERTY::WRITE);
    chOtaControl_ =
        service->createCharacteristic(uuid::OTA_CONTROL, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::NOTIFY);
    chOtaData_ = service->createCharacteristic(uuid::OTA_DATA, NIMBLE_PROPERTY::WRITE_NR);

    chMusic_->setCallbacks(new MusicCharCallbacks(this));
    chNavigation_->setCallbacks(new NavigationCharCallbacks(this));
    chSettings_->setCallbacks(new SettingsCharCallbacks(this));
    chWeather_->setCallbacks(new WeatherCharCallbacks(this));
    chNotifications_->setCallbacks(new NotificationsCharCallbacks(this));
    chOtaControl_->setCallbacks(new OtaControlCharCallbacks(this));
    chOtaData_->setCallbacks(new OtaDataCharCallbacks(this));

    rd::ble::codec::DeviceInfo info;
    info.model = fw::MODEL;
    info.firmware = fw::VERSION;
    info.hardware = fw::HARDWARE_REV;
    info.serial = deviceName;  // no separate serial EEPROM on the reference board; MAC-derived name doubles as one
    info.protocolVersion = fw::PROTOCOL_VERSION;
    chDeviceInfo_->setValue(rd::ble::codec::encodeDeviceInfo(info));

    service->start();

    // §1: "Advertises the primary service UUID ... so apps can filter scan
    // results without connecting." The device name itself was already
    // established by NimBLEDevice::init(deviceName) above and is included
    // in the scan response automatically.
    NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
    adv->addServiceUUID(uuid::SERVICE);
    adv->start();

    RD_LOGI(TAG, "advertising started");
}

void GattServer::notifyBattery(const rd::ble::codec::BatteryStatus& status) {
    if (!chBattery_) return;
    chBattery_->setValue(rd::ble::codec::encodeBattery(status));
    chBattery_->notify();
}

void GattServer::notifyRideData(const std::string& rideDataJson) {
    if (!chRideData_) return;
    chRideData_->setValue(rideDataJson);
    chRideData_->notify();
}

void GattServer::notifyMusicNowPlaying(const rd::ble::codec::NowPlaying& np) {
    if (!chMusic_) return;
    chMusic_->setValue(rd::ble::codec::encodeNowPlaying(np));
    chMusic_->notify();
}

void GattServer::notifyMusicCommand(rd::ble::codec::MusicCommandAction action, uint8_t volumeValue) {
    if (!chMusic_) return;
    // Command frames are transient (device -> phone button-press signal),
    // so this intentionally overwrites the "nowPlaying" value that a Read
    // would otherwise return; the phone reconciles via its own player
    // state and firmware re-notifies "nowPlaying" on the next track/state
    // change per BLE_PROTOCOL.md §4.
    chMusic_->setValue(rd::ble::codec::encodeMusicCommand(action, volumeValue));
    chMusic_->notify();
}

void GattServer::notifySettings(const rd::ble::codec::SettingsData& settings) {
    if (!chSettings_) return;
    chSettings_->setValue(rd::ble::codec::encodeSettings(settings));
    chSettings_->notify();
}

void GattServer::notifyOtaEvent(const rd::ble::codec::OtaControlEvent& event) {
    if (!chOtaControl_) return;
    chOtaControl_->setValue(rd::ble::codec::encodeOtaEvent(event));
    chOtaControl_->notify();
}

bool GattServer::hasConnectedClient() const {
    return server_ && server_->getConnectedCount() > 0;
}

}  // namespace rd::bluetooth
