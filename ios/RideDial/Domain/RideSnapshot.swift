import Foundation

/// BLE_PROTOCOL.md §3.3 — Ride Data characteristic. Notify @ 1 Hz while
/// `state != idle` (plus one immediate snapshot on connect), Device→Phone.
///
/// Firmware emits the full superset of fields documented below, but per
/// protocol §5 ("Apps must treat any missing/absent field as 'unknown,'
/// not zero") every property here is Optional even though most are
/// present in the steady-state payload. `cadence`/`heartRate`/`elevationM`
/// are reserved fields that stay `null` until those sensor types ship
/// (see docs/FUTURE_EXTENSIONS.md).
struct RideSnapshot: Codable, Equatable {
    enum State: String, Codable {
        case idle, riding, paused
    }

    enum Units: String, Codable {
        case metric, imperial
    }

    var state: State?
    var speed: Double?
    var avgSpeed: Double?
    var maxSpeed: Double?
    var distance: Double?
    var distanceRemaining: Double?
    var tripTimeSec: Int?
    var movingTimeSec: Int?
    var segmentElapsedSec: Int?
    var calories: Int?
    var cadence: Int?
    var heartRate: Int?
    var elevationM: Double?
    var battery: Int?
    var temperature: Double?
    var weather: String?
    var music: String?
    var artist: String?
    var units: Units?
    var lastKmCrossed: Int?
    var timestamp: Int?
}
