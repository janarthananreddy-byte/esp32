// OTA Control codec — docs/BLE_PROTOCOL.md §3.9. JSON control channel; the
// binary chunk stream (OTA Data characteristic) is handled directly by
// ota/OtaManager, not by this codec.
#pragma once

#include <cstdint>
#include <string>

namespace rd::ble::codec {

// --- Phone -> Device -------------------------------------------------------
enum class OtaAction { Begin, Abort, Commit, Unknown };

struct OtaControlRequest {
    OtaAction action = OtaAction::Unknown;
    uint32_t sizeBytes = 0;
    std::string sha256;
    std::string version;
};

bool decodeOtaControl(const std::string& jsonText, OtaControlRequest& out);

// --- Device -> Phone ---------------------------------------------------------
enum class OtaStatus { Receiving, Verifying, Success, Error };

struct OtaControlEvent {
    OtaStatus status = OtaStatus::Receiving;
    uint8_t progressPct = 0;     // valid for Receiving
    std::string version;         // valid for Success
    std::string errorCode;       // valid for Error, e.g. "sha_mismatch"
};

// {"status":"receiving","progressPct":42} / {"status":"verifying"} /
// {"status":"success","version":"1.3.0"} / {"status":"error","code":"sha_mismatch"}
std::string encodeOtaEvent(const OtaControlEvent& event);

}  // namespace rd::ble::codec
