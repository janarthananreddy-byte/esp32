import Foundation

/// Codec for the Phone Notifications characteristic (BLE_PROTOCOL.md §3.8,
/// Write only).
enum NotificationCodec {
    static func encode(_ payload: NotificationPayload) throws -> Data {
        try RideDialJSON.encoder.encode(payload)
    }
}
