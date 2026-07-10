import CoreBluetooth
import Foundation

/// High-level connection state surfaced to the UI. This is intentionally
/// richer than `CBPeripheralState` so the Pairing/Dashboard screens can
/// distinguish "scanning" from "no Bluetooth permission" from "connected".
enum BLEConnectionState: Equatable {
    case poweredOff
    case unauthorized
    case unsupported
    case disconnected
    case scanning
    case connecting
    case discoveringServices
    case connected
    case disconnecting

    var isBusyConnecting: Bool {
        self == .connecting || self == .discoveringServices
    }

    var displayText: String {
        switch self {
        case .poweredOff: return "Bluetooth is off"
        case .unauthorized: return "Bluetooth access denied"
        case .unsupported: return "Bluetooth unsupported"
        case .disconnected: return "Not connected"
        case .scanning: return "Scanning for devices"
        case .connecting: return "Connecting…"
        case .discoveringServices: return "Connecting…"
        case .connected: return "Connected"
        case .disconnecting: return "Disconnecting…"
        }
    }
}

/// A scan-result row for the Pairing screen.
struct DiscoveredDevice: Identifiable, Equatable {
    let id: UUID
    let name: String
    var rssi: Int
    let peripheral: CBPeripheral

    static func == (lhs: DiscoveredDevice, rhs: DiscoveredDevice) -> Bool {
        lhs.id == rhs.id && lhs.rssi == rhs.rssi && lhs.name == rhs.name
    }
}
