// Phone Notifications codec — docs/BLE_PROTOCOL.md §3.8. Write only,
// Phone->Device. `NotificationType` is also reused by SettingsCodec for
// the `notificationTypesEnabled` array (extended settings object).
#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace rd::ble::codec {

enum class NotificationType { Call, Sms, WhatsApp, Telegram, Signal, Messenger, Email, Count };

constexpr size_t NOTIFICATION_TYPE_COUNT = static_cast<size_t>(NotificationType::Count);

inline const char* notificationTypeToString(NotificationType t) {
    switch (t) {
        case NotificationType::Call: return "call";
        case NotificationType::Sms: return "sms";
        case NotificationType::WhatsApp: return "whatsapp";
        case NotificationType::Telegram: return "telegram";
        case NotificationType::Signal: return "signal";
        case NotificationType::Messenger: return "messenger";
        case NotificationType::Email: return "email";
        default: return "call";
    }
}

inline bool notificationTypeFromString(const std::string& s, NotificationType& out) {
    static constexpr std::array<const char*, NOTIFICATION_TYPE_COUNT> kNames = {
        "call", "sms", "whatsapp", "telegram", "signal", "messenger", "email"};
    for (size_t i = 0; i < NOTIFICATION_TYPE_COUNT; i++) {
        if (s == kNames[i]) {
            out = static_cast<NotificationType>(i);
            return true;
        }
    }
    return false;
}

struct NotificationPayload {
    NotificationType type = NotificationType::Sms;
    std::string title;   // caller name/number for type:"call"
    std::string body;    // empty for type:"call"
    int32_t id = 0;
};

// Returns false (payload dropped, per §5) on malformed JSON or unknown type.
bool decodeNotification(const std::string& jsonText, NotificationPayload& out);

}  // namespace rd::ble::codec
