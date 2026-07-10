import Foundation

/// Codec for the Device Info characteristic (BLE_PROTOCOL.md §3.1, Read only).
enum DeviceInfoCodec {
    static func decode(_ data: Data) throws -> DeviceInfo {
        try RideDialJSON.decoder.decode(DeviceInfo.self, from: data)
    }
}
