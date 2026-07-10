#include "OtaManager.h"

#include <algorithm>
#include <cstdio>

#include "../utils/Logger.h"

namespace rd::ota {

using rd::ble::codec::OtaAction;
using rd::ble::codec::OtaControlEvent;
using rd::ble::codec::OtaControlRequest;
using rd::ble::codec::OtaStatus;

void OtaManager::handleControl(const OtaControlRequest& req) {
    switch (req.action) {
        case OtaAction::Begin:
            beginUpdate(req);
            break;
        case OtaAction::Abort:
            abortUpdate("aborted by phone");
            break;
        case OtaAction::Commit:
            commitUpdate();
            break;
        case OtaAction::Unknown:
            RD_LOGW("OtaManager", "ignoring unknown OTA control action");
            break;
    }
}

void OtaManager::beginUpdate(const OtaControlRequest& req) {
    if (phase_ == OtaPhase::Receiving) {
        abortUpdate("new begin while already receiving");
    }

    updatePartition_ = esp_ota_get_next_update_partition(nullptr);
    if (updatePartition_ == nullptr) {
        RD_LOGE("OtaManager", "no OTA partition available");
        OtaControlEvent ev;
        ev.status = OtaStatus::Error;
        ev.errorCode = "no_ota_partition";
        emit(ev);
        return;
    }

    if (req.sizeBytes == 0 || req.sizeBytes > updatePartition_->size) {
        OtaControlEvent ev;
        ev.status = OtaStatus::Error;
        ev.errorCode = "invalid_size";
        emit(ev);
        return;
    }

    esp_err_t err = esp_ota_begin(updatePartition_, req.sizeBytes, &otaHandle_);
    if (err != ESP_OK) {
        RD_LOGE("OtaManager", "esp_ota_begin failed: %d", err);
        OtaControlEvent ev;
        ev.status = OtaStatus::Error;
        ev.errorCode = "ota_begin_failed";
        emit(ev);
        return;
    }

    expectedSizeBytes_ = req.sizeBytes;
    expectedSha256Hex_ = req.sha256;
    pendingVersion_ = req.version;
    receivedBytes_ = 0;
    phase_ = OtaPhase::Receiving;

    mbedtls_sha256_init(&sha_);
    mbedtls_sha256_starts(&sha_, /*is224=*/0);

    RD_LOGI("OtaManager", "OTA begin: %lu bytes -> %s", static_cast<unsigned long>(req.sizeBytes),
            updatePartition_->label);

    OtaControlEvent ev;
    ev.status = OtaStatus::Receiving;
    ev.progressPct = 0;
    emit(ev);
}

void OtaManager::handleDataChunk(const uint8_t* data, size_t len) {
    if (phase_ != OtaPhase::Receiving) {
        RD_LOGW("OtaManager", "dropping OTA data chunk, no update in progress");
        return;
    }

    esp_err_t err = esp_ota_write(otaHandle_, data, len);
    if (err != ESP_OK) {
        RD_LOGE("OtaManager", "esp_ota_write failed: %d", err);
        abortUpdate("write_failed");
        OtaControlEvent ev;
        ev.status = OtaStatus::Error;
        ev.errorCode = "write_failed";
        emit(ev);
        return;
    }

    mbedtls_sha256_update(&sha_, data, len);
    receivedBytes_ += static_cast<uint32_t>(len);

    const uint8_t pct = expectedSizeBytes_ > 0
                             ? static_cast<uint8_t>(std::min<uint32_t>(
                                   100, (receivedBytes_ * 100u) / expectedSizeBytes_))
                             : 0;

    OtaControlEvent ev;
    ev.status = OtaStatus::Receiving;
    ev.progressPct = pct;
    emit(ev);

    if (receivedBytes_ >= expectedSizeBytes_) {
        phase_ = OtaPhase::Verifying;
        OtaControlEvent verifying;
        verifying.status = OtaStatus::Verifying;
        emit(verifying);
    }
}

void OtaManager::commitUpdate() {
    if (phase_ != OtaPhase::Verifying) {
        RD_LOGW("OtaManager", "commit requested but image not fully received yet");
        OtaControlEvent ev;
        ev.status = OtaStatus::Error;
        ev.errorCode = "not_ready";
        emit(ev);
        return;
    }

    uint8_t digest[32];
    mbedtls_sha256_finish(&sha_, digest);
    mbedtls_sha256_free(&sha_);
    const std::string actualHex = bytesToHex(digest, sizeof(digest));

    std::string expectedLower = expectedSha256Hex_;
    std::transform(expectedLower.begin(), expectedLower.end(), expectedLower.begin(), ::tolower);

    if (actualHex != expectedLower) {
        RD_LOGE("OtaManager", "SHA-256 mismatch: expected %s got %s", expectedLower.c_str(),
                actualHex.c_str());
        esp_ota_abort(otaHandle_);
        phase_ = OtaPhase::Error;
        OtaControlEvent ev;
        ev.status = OtaStatus::Error;
        ev.errorCode = "sha_mismatch";
        emit(ev);
        return;
    }

    esp_err_t err = esp_ota_end(otaHandle_);
    if (err != ESP_OK) {
        RD_LOGE("OtaManager", "esp_ota_end failed: %d", err);
        phase_ = OtaPhase::Error;
        OtaControlEvent ev;
        ev.status = OtaStatus::Error;
        ev.errorCode = "ota_end_failed";
        emit(ev);
        return;
    }

    err = esp_ota_set_boot_partition(updatePartition_);
    if (err != ESP_OK) {
        RD_LOGE("OtaManager", "esp_ota_set_boot_partition failed: %d", err);
        phase_ = OtaPhase::Error;
        OtaControlEvent ev;
        ev.status = OtaStatus::Error;
        ev.errorCode = "set_boot_partition_failed";
        emit(ev);
        return;
    }

    phase_ = OtaPhase::Done;
    OtaControlEvent ev;
    ev.status = OtaStatus::Success;
    ev.version = pendingVersion_;
    emit(ev);

    RD_LOGI("OtaManager", "OTA committed, rebooting into %s", pendingVersion_.c_str());
    // Give the BLE notify a moment to actually go out over the air before
    // resetting; bluetooth/GattServer schedules the real esp_restart() a
    // short delay after seeing this Success event so the phone gets the
    // confirmation. OtaManager itself does not call esp_restart() here.
}

void OtaManager::abortUpdate(const char* reason) {
    if (phase_ == OtaPhase::Receiving || phase_ == OtaPhase::Verifying) {
        esp_ota_abort(otaHandle_);
        mbedtls_sha256_free(&sha_);
    }
    RD_LOGW("OtaManager", "OTA aborted: %s", reason);
    phase_ = OtaPhase::Idle;
    otaHandle_ = 0;
    receivedBytes_ = 0;
    expectedSizeBytes_ = 0;
}

void OtaManager::emit(const OtaControlEvent& event) {
    if (sink_) sink_(event);
}

std::string OtaManager::bytesToHex(const uint8_t* bytes, size_t len) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; i++) {
        out += kHex[(bytes[i] >> 4) & 0x0F];
        out += kHex[bytes[i] & 0x0F];
    }
    return out;
}

void OtaManager::confirmHealthyBoot() {
    esp_ota_mark_app_valid_cancel_rollback();
}

}  // namespace rd::ota
