import Foundation

/// BLE_PROTOCOL.md §3.8 — Phone Notifications characteristic. Write only,
/// Phone→Device. See Notifications/NotificationRelay.swift for the honest
/// writeup on why iOS cannot read arbitrary third-party app notifications
/// the way Android's NotificationListenerService can — this struct/codec
/// pair is the complete, testable wire format regardless of how content
/// reaches the phone.
struct NotificationPayload: Codable, Equatable {
    /// For `type == .call`, `title` is the caller name/number and `body`
    /// is empty, per protocol.
    enum Kind: String, Codable, CaseIterable, Identifiable {
        case call, sms, whatsapp, telegram, signal, messenger, email

        var id: String { rawValue }

        var displayName: String {
            switch self {
            case .call: return "Calls"
            case .sms: return "SMS"
            case .whatsapp: return "WhatsApp"
            case .telegram: return "Telegram"
            case .signal: return "Signal"
            case .messenger: return "Messenger"
            case .email: return "Email"
            }
        }
    }

    var type: Kind
    var title: String
    var body: String
    var id: Int
}
