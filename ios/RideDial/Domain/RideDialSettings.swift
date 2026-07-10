import Foundation

/// BLE_PROTOCOL.md §3.6 — Settings characteristic. Read/Write/Notify,
/// bidirectional; the device is the source of truth. The app writes a
/// partial or full object to change settings (firmware merges by key) and
/// firmware notifies the full merged object back so all connected clients
/// stay in sync. Every field is Optional so a *partial* write can be
/// expressed simply by leaving the untouched fields `nil` — Swift's
/// synthesized `Encodable` conformance omits `nil` Optional properties
/// entirely rather than encoding `null`, which matches firmware's
/// merge-by-present-key semantics.
struct RideDialSettings: Codable, Equatable {
    enum Theme: String, Codable { case dark, light }
    enum Units: String, Codable { case metric, imperial }
    enum ClockFormat: String, Codable {
        case h24 = "24h"
        case h12 = "12h"
    }
    enum NightMode: String, Codable { case auto, on, off }

    var theme: Theme?
    var brightness: Int?
    var units: Units?
    var clockFormat: ClockFormat?
    var autoSleepSec: Int?
    var screenTimeoutSec: Int?
    var accentColor: String?
    var nightMode: NightMode?
    var bluetoothEnabled: Bool?
}
