import Foundation

/// Codec for the Weather characteristic (BLE_PROTOCOL.md §3.7, Write only).
enum WeatherCodec {
    static func encode(_ payload: WeatherPayload) throws -> Data {
        try RideDialJSON.encoder.encode(payload)
    }
}
