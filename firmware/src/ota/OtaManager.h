// OtaManager — OTA Control (JSON) + OTA Data (binary) handling per
// docs/BLE_PROTOCOL.md §3.9. Wraps esp_ota_* and streams a SHA-256 digest
// of the incoming image so `commit` can verify integrity before switching
// boot partitions.
//
// Device-only (esp_ota_ops.h, mbedtls); not compiled under `native`. The
// JSON control-frame shapes it emits are defined in
// bluetooth/codecs/OtaCodec.h (which IS natively tested).
#pragma once

#include <esp_ota_ops.h>
#include <functional>
#include <mbedtls/sha256.h>
#include <string>

#include "../bluetooth/codecs/OtaCodec.h"

namespace rd::ota {

using OtaEventSink = std::function<void(const rd::ble::codec::OtaControlEvent&)>;

enum class OtaPhase { Idle, Receiving, Verifying, Done, Error };

class OtaManager {
public:
    // Wired to bluetooth/GattServer, which notifies the OTA Control
    // characteristic with whatever this callback is given.
    void onEvent(OtaEventSink sink) { sink_ = std::move(sink); }

    // Handles a decoded OTA Control write (begin/abort/commit).
    void handleControl(const rd::ble::codec::OtaControlRequest& req);

    // Handles one raw chunk written to the OTA Data characteristic.
    // Ignored (with a warning) if no `begin` is in progress.
    void handleDataChunk(const uint8_t* data, size_t len);

    // Call once at startup after LVGL + BLE are confirmed healthy, per
    // docs/FUTURE_EXTENSIONS.md "OTA rollback": marks the currently
    // running app valid so the bootloader won't roll back on next boot.
    static void confirmHealthyBoot();

    OtaPhase phase() const { return phase_; }

private:
    OtaPhase phase_ = OtaPhase::Idle;
    OtaEventSink sink_;

    const esp_partition_t* updatePartition_ = nullptr;
    esp_ota_handle_t otaHandle_ = 0;
    mbedtls_sha256_context sha_;

    uint32_t expectedSizeBytes_ = 0;
    uint32_t receivedBytes_ = 0;
    std::string expectedSha256Hex_;
    std::string pendingVersion_;

    void beginUpdate(const rd::ble::codec::OtaControlRequest& req);
    void abortUpdate(const char* reason);
    void commitUpdate();
    void emit(const rd::ble::codec::OtaControlEvent& event);

    static std::string bytesToHex(const uint8_t* bytes, size_t len);
};

}  // namespace rd::ota
