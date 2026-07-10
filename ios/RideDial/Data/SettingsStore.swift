import Combine
import Foundation

/// UserDefaults-backed settings repository. Mirrors the device's
/// `RideDialSettings` (BLE_PROTOCOL.md §3.6) plus a handful of phone-only
/// preferences that never cross BLE (notification-type toggles, weather
/// refresh interval, OTA firmware URL). The device is the source of truth
/// for the shared fields — `apply(deviceSettings:)` is called whenever the
/// Settings characteristic notifies, and this store's local copy exists so
/// the Settings screen has something sensible to show before the first
/// notify arrives (or while disconnected).
final class SettingsStore: ObservableObject {
    static let shared = SettingsStore()

    private let defaults: UserDefaults

    // Mirrors RideDialSettings (device-synced fields)
    @Published var theme: RideDialSettings.Theme { didSet { defaults.set(theme.rawValue, forKey: Keys.theme) } }
    @Published var brightness: Int { didSet { defaults.set(brightness, forKey: Keys.brightness) } }
    @Published var units: RideDialSettings.Units { didSet { defaults.set(units.rawValue, forKey: Keys.units) } }
    @Published var clockFormat: RideDialSettings.ClockFormat { didSet { defaults.set(clockFormat.rawValue, forKey: Keys.clockFormat) } }
    @Published var autoSleepSec: Int { didSet { defaults.set(autoSleepSec, forKey: Keys.autoSleepSec) } }
    @Published var screenTimeoutSec: Int { didSet { defaults.set(screenTimeoutSec, forKey: Keys.screenTimeoutSec) } }
    @Published var accentColorHex: String { didSet { defaults.set(accentColorHex, forKey: Keys.accentColorHex) } }
    @Published var nightMode: RideDialSettings.NightMode { didSet { defaults.set(nightMode.rawValue, forKey: Keys.nightMode) } }
    @Published var bluetoothEnabled: Bool { didSet { defaults.set(bluetoothEnabled, forKey: Keys.bluetoothEnabled) } }

    // Phone-only preferences (never written to the device)
    @Published var enabledNotificationTypes: Set<NotificationPayload.Kind> {
        didSet { defaults.set(enabledNotificationTypes.map(\.rawValue), forKey: Keys.enabledNotificationTypes) }
    }
    @Published var weatherRefreshIntervalMin: Int { didSet { defaults.set(weatherRefreshIntervalMin, forKey: Keys.weatherRefreshIntervalMin) } }
    @Published var otaFirmwareURLString: String { didSet { defaults.set(otaFirmwareURLString, forKey: Keys.otaFirmwareURLString) } }

    private enum Keys {
        static let theme = "settings.theme"
        static let brightness = "settings.brightness"
        static let units = "settings.units"
        static let clockFormat = "settings.clockFormat"
        static let autoSleepSec = "settings.autoSleepSec"
        static let screenTimeoutSec = "settings.screenTimeoutSec"
        static let accentColorHex = "settings.accentColorHex"
        static let nightMode = "settings.nightMode"
        static let bluetoothEnabled = "settings.bluetoothEnabled"
        static let enabledNotificationTypes = "settings.enabledNotificationTypes"
        static let weatherRefreshIntervalMin = "settings.weatherRefreshIntervalMin"
        static let otaFirmwareURLString = "settings.otaFirmwareURLString"
    }

    init(defaults: UserDefaults = .standard) {
        self.defaults = defaults
        theme = RideDialSettings.Theme(rawValue: defaults.string(forKey: Keys.theme) ?? "") ?? .dark
        brightness = defaults.object(forKey: Keys.brightness) as? Int ?? 80
        units = RideDialSettings.Units(rawValue: defaults.string(forKey: Keys.units) ?? "") ?? .metric
        clockFormat = RideDialSettings.ClockFormat(rawValue: defaults.string(forKey: Keys.clockFormat) ?? "") ?? .h24
        autoSleepSec = defaults.object(forKey: Keys.autoSleepSec) as? Int ?? 30
        screenTimeoutSec = defaults.object(forKey: Keys.screenTimeoutSec) as? Int ?? 60
        accentColorHex = defaults.string(forKey: Keys.accentColorHex) ?? "#4cc38a"
        nightMode = RideDialSettings.NightMode(rawValue: defaults.string(forKey: Keys.nightMode) ?? "") ?? .auto
        bluetoothEnabled = defaults.object(forKey: Keys.bluetoothEnabled) as? Bool ?? true
        let storedTypes = defaults.stringArray(forKey: Keys.enabledNotificationTypes) ?? NotificationPayload.Kind.allCases.map(\.rawValue)
        enabledNotificationTypes = Set(storedTypes.compactMap(NotificationPayload.Kind.init(rawValue:)))
        weatherRefreshIntervalMin = defaults.object(forKey: Keys.weatherRefreshIntervalMin) as? Int ?? 15
        otaFirmwareURLString = defaults.string(forKey: Keys.otaFirmwareURLString) ?? ""
    }

    /// Applies a (possibly partial) settings object notified by the
    /// device, overwriting only the fields that were present — matches
    /// firmware's own merge-by-key semantics on the way back.
    func apply(deviceSettings: RideDialSettings) {
        if let v = deviceSettings.theme { theme = v }
        if let v = deviceSettings.brightness { brightness = v }
        if let v = deviceSettings.units { units = v }
        if let v = deviceSettings.clockFormat { clockFormat = v }
        if let v = deviceSettings.autoSleepSec { autoSleepSec = v }
        if let v = deviceSettings.screenTimeoutSec { screenTimeoutSec = v }
        if let v = deviceSettings.accentColor { accentColorHex = v }
        if let v = deviceSettings.nightMode { nightMode = v }
        if let v = deviceSettings.bluetoothEnabled { bluetoothEnabled = v }
    }

    /// Builds a full `RideDialSettings` object to write back to the device.
    func asDeviceSettings() -> RideDialSettings {
        RideDialSettings(
            theme: theme,
            brightness: brightness,
            units: units,
            clockFormat: clockFormat,
            autoSleepSec: autoSleepSec,
            screenTimeoutSec: screenTimeoutSec,
            accentColor: accentColorHex,
            nightMode: nightMode,
            bluetoothEnabled: bluetoothEnabled
        )
    }
}
