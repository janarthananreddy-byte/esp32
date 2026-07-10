import Foundation

/// Codec for the Battery characteristic (BLE_PROTOCOL.md §3.2, Read + Notify).
enum BatteryCodec {
    static func decode(_ data: Data) throws -> BatteryStatus {
        try RideDialJSON.decoder.decode(BatteryStatus.self, from: data)
    }
}
