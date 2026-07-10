import Foundation

/// BLE_PROTOCOL.md §3.1 — Device Info characteristic. Read only, Device→Phone.
/// Fetched once right after connect; may be re-read on demand (e.g. after
/// an OTA update completes, to confirm the new `firmware` string).
struct DeviceInfo: Codable, Equatable {
    var model: String
    var firmware: String
    var hardware: String
    var serial: String
    var protocolVersion: Int
}
