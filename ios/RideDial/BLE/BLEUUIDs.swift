import CoreBluetooth

/// GATT service/characteristic UUIDs — must match docs/BLE_PROTOCOL.md §2
/// EXACTLY. The firmware team is coding the NimBLE GATT server against
/// these same UUID strings concurrently; do not change these without
/// updating the protocol doc first.
enum RideDialGATT {
    static let service = CBUUID(string: "8e400000-f315-4f60-9fb8-524944454449")

    static let deviceInfo = CBUUID(string: "8e400001-f315-4f60-9fb8-524944454449")
    static let battery = CBUUID(string: "8e400002-f315-4f60-9fb8-524944454449")
    static let rideData = CBUUID(string: "8e400003-f315-4f60-9fb8-524944454449")
    static let musicControl = CBUUID(string: "8e400004-f315-4f60-9fb8-524944454449")
    static let navigation = CBUUID(string: "8e400005-f315-4f60-9fb8-524944454449")
    static let settings = CBUUID(string: "8e400006-f315-4f60-9fb8-524944454449")
    static let weather = CBUUID(string: "8e400007-f315-4f60-9fb8-524944454449")
    static let notifications = CBUUID(string: "8e400008-f315-4f60-9fb8-524944454449")
    static let otaControl = CBUUID(string: "8e400009-f315-4f60-9fb8-524944454449")
    static let otaData = CBUUID(string: "8e40000a-f315-4f60-9fb8-524944454449")

    /// Characteristics we subscribe to (CCCD notify enable) right after
    /// service discovery, per the "Properties" column in BLE_PROTOCOL.md §2.
    static let notifyCharacteristics: Set<CBUUID> = [battery, rideData, musicControl, settings, otaControl]

    /// Every characteristic under the RideDial service, used as the
    /// `discoverCharacteristics(_:for:)` filter.
    static let allCharacteristics: [CBUUID] = [
        deviceInfo, battery, rideData, musicControl, navigation,
        settings, weather, notifications, otaControl, otaData,
    ]
}
