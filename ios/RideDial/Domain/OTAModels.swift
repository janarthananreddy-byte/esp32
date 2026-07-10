import Foundation

/// BLE_PROTOCOL.md §3.9 — OTA Control (JSON) + OTA Data (raw binary).

/// Phone→Device control frames written to the OTA Control characteristic.
enum OTAControlRequest: Equatable {
    case begin(sizeBytes: Int, sha256: String, version: String)
    case abort
    case commit
}

/// Device→Phone progress/result notifications on the OTA Control characteristic.
struct OTAControlResponse: Codable, Equatable {
    enum Status: String, Codable {
        case receiving, verifying, success, error
    }

    var status: Status
    var progressPct: Int?
    var version: String?
    var code: String?
}
