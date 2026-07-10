import Foundation

/// A small durable mailbox in the shared App Group container that the
/// Share Extension (RideDialShareExtension target) writes to and the main
/// app drains on foreground/activation.
///
/// Extensions run in their own process and cannot reach into the main
/// app's live `RideDialBLEManager` — a BLE central connection is owned by
/// exactly one process' `CBCentralManager`, and the main app (not the
/// extension) is the one that stays connected to the head unit. So this
/// App Group `UserDefaults` suite is the realistic hand-off point: the
/// extension enqueues, the main app dequeues and relays over BLE via
/// `NotificationRelay.drainSharedQueue()`.
enum SharedNotificationStore {
    /// Must match the `com.apple.security.application-groups` entitlement
    /// on both the RideDial and RideDialShareExtension targets (see
    /// project.yml).
    static let appGroupID = "group.com.ridedial.shared"
    private static let key = "pendingSharedNotifications"

    struct PendingItem: Codable {
        var type: NotificationPayload.Kind
        var title: String
        var body: String
        var id: Int
        var queuedAt: Date
    }

    private static var defaults: UserDefaults? {
        UserDefaults(suiteName: appGroupID)
    }

    /// Called from the Share Extension when the user taps "Post".
    static func enqueue(type: NotificationPayload.Kind, title: String, body: String) {
        guard let defaults else { return }
        var items = pending()
        items.append(PendingItem(type: type, title: title, body: body, id: Int(Date().timeIntervalSince1970), queuedAt: Date()))
        if let data = try? JSONEncoder().encode(items) {
            defaults.set(data, forKey: key)
        }
    }

    /// Called from the main app to drain and relay everything queued
    /// while it wasn't running.
    static func drainPending() -> [PendingItem] {
        guard let defaults else { return [] }
        let items = pending()
        defaults.removeObject(forKey: key)
        return items
    }

    private static func pending() -> [PendingItem] {
        guard let defaults, let data = defaults.data(forKey: key) else { return [] }
        return (try? JSONDecoder().decode([PendingItem].self, from: data)) ?? []
    }
}
