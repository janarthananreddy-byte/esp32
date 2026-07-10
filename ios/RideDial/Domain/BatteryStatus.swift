import Foundation

/// BLE_PROTOCOL.md §3.2 — Battery characteristic. Read + Notify (firmware
/// notifies on >=1% change or a charge-state flip, min interval 5s),
/// Device→Phone.
struct BatteryStatus: Codable, Equatable {
    var level: Int
    var charging: Bool
    var voltageMv: Int
    var lowBattery: Bool
}
