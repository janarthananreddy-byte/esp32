import Foundation

/// Codec for the Navigation characteristic (BLE_PROTOCOL.md §3.5, Write only).
enum NavigationCodec {
    static func encode(_ state: NavState) throws -> Data {
        try RideDialJSON.encoder.encode(state)
    }
}
