import Foundation

/// Relay for the Phone Notifications characteristic
/// (BLE_PROTOCOL.md §3.8, Phone→Device write only).
///
/// Platform limitation (documented honestly): iOS sandboxes every app —
/// there is no equivalent of Android's `NotificationListenerService` that
/// lets a third-party app read the content of *other* apps' notifications
/// system-wide. A `UNNotificationServiceExtension` only lets the *owning*
/// app modify its own push payloads before display; it cannot observe
/// WhatsApp's or Messages' notifications. There is no general "forward any
/// app's notification" capability available to third-party iOS apps.
///
/// What IS realistic and implemented here:
/// 1. This relay's `send(_:)` — the BLE write path and JSON codec are
///    fully real and match the protocol exactly, so the device/firmware
///    side is completely testable independent of how a notification's
///    content reaches the phone.
/// 2. A Share Extension (see ../../RideDialShareExtension) as the
///    best-effort real mechanism: the user shares a notification's text
///    (many apps expose a "Share"/"Copy" action on a long-pressed
///    notification or message, feeding the system Share Sheet) to
///    RideDial, which relays it over BLE via `SharedNotificationStore` +
///    this same relay. This requires user action per item; it is not
///    automatic or system-wide.
/// 3. This feature is realistically Android-primary: the Android
///    companion app's `NotificationListenerService` (android/notifications/)
///    can forward notifications automatically and generically. iOS users
///    get the manual Share Extension path as the closest equivalent
///    Apple allows.
final class NotificationRelay {
    private weak var bleManager: RideDialBLEManager?
    private let settings: SettingsStore

    init(bleManager: RideDialBLEManager, settings: SettingsStore = .shared) {
        self.bleManager = bleManager
        self.settings = settings
    }

    /// Sends a notification payload to the device, honoring the
    /// per-type enable/disable toggles in Settings. Returns `false` if the
    /// type is currently disabled (nothing was sent).
    @discardableResult
    func send(_ payload: NotificationPayload) -> Bool {
        guard settings.enabledNotificationTypes.contains(payload.type) else { return false }
        bleManager?.writeNotification(payload)
        return true
    }

    /// Drains anything queued by the Share Extension (see
    /// `SharedNotificationStore`) and relays each item. Call this on app
    /// foreground/activation.
    func drainSharedQueue() {
        for item in SharedNotificationStore.drainPending() {
            send(NotificationPayload(type: item.type, title: item.title, body: item.body, id: item.id))
        }
    }
}
