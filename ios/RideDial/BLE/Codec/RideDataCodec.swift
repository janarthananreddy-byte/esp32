import Foundation

/// Codec for the Ride Data characteristic (BLE_PROTOCOL.md §3.3, Notify only).
enum RideDataCodec {
    static func decode(_ data: Data) throws -> RideSnapshot {
        try RideDialJSON.decoder.decode(RideSnapshot.self, from: data)
    }
}
