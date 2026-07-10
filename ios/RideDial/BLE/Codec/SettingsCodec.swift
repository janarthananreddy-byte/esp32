import Foundation

/// Codec for the Settings characteristic (BLE_PROTOCOL.md §3.6,
/// Read/Write/Notify, bidirectional).
enum SettingsCodec {
    static func decode(_ data: Data) throws -> RideDialSettings {
        try RideDialJSON.decoder.decode(RideDialSettings.self, from: data)
    }

    /// Encodes only the non-nil fields, matching firmware's merge-by-key
    /// write semantics (BLE_PROTOCOL.md §3.6: "App writes a partial or
    /// full object to change settings; firmware merges by key").
    static func encode(_ settings: RideDialSettings) throws -> Data {
        try RideDialJSON.encoder.encode(settings)
    }
}
