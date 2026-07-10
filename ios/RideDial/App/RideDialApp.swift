import SwiftData
import SwiftUI

@main
struct RideDialApp: App {
    // Forces `RideDialBLEManager.shared` to exist before scene setup —
    // see RideDialAppDelegate's doc comment for why this matters for
    // CoreBluetooth background restoration.
    @UIApplicationDelegateAdaptor(RideDialAppDelegate.self) private var appDelegate
    @Environment(\.scenePhase) private var scenePhase

    @StateObject private var bleManager = RideDialBLEManager.shared
    @StateObject private var settingsStore = SettingsStore.shared
    @StateObject private var musicBridge: MusicBridge
    @StateObject private var weatherService: WeatherService
    @StateObject private var otaManager: OTAManager
    @StateObject private var locationRecorder: RideLocationRecorder
    @StateObject private var rideSessionController: RideSessionController

    private let notificationRelay: NotificationRelay
    private let navigationRelay: NavigationRelay
    private let modelContainer: ModelContainer

    init() {
        let ble = RideDialBLEManager.shared

        let ota = OTAManager(bleManager: ble)
        ota.observe(ble.$otaProgress)
        _otaManager = StateObject(wrappedValue: ota)

        _musicBridge = StateObject(wrappedValue: MusicBridge(bleManager: ble))
        _weatherService = StateObject(wrappedValue: WeatherService(bleManager: ble))

        let recorder = RideLocationRecorder()
        _locationRecorder = StateObject(wrappedValue: recorder)
        _rideSessionController = StateObject(wrappedValue: RideSessionController(bleManager: ble, locationRecorder: recorder))

        notificationRelay = NotificationRelay(bleManager: ble)
        navigationRelay = NavigationRelay(bleManager: ble)

        do {
            modelContainer = try ModelContainer(for: RideRecord.self, RidePointRecord.self)
        } catch {
            fatalError("Failed to create SwiftData ModelContainer: \(error)")
        }
    }

    var body: some Scene {
        WindowGroup {
            RootView()
                .environmentObject(bleManager)
                .environmentObject(settingsStore)
                .environmentObject(musicBridge)
                .environmentObject(weatherService)
                .environmentObject(otaManager)
                .environmentObject(locationRecorder)
                .environmentObject(rideSessionController)
                .modelContainer(modelContainer)
                .task {
                    rideSessionController.attach(modelContext: modelContainer.mainContext)
                    musicBridge.start()
                    weatherService.start(intervalMinutes: settingsStore.weatherRefreshIntervalMin)
                }
                .onReceive(bleManager.$settings.compactMap { $0 }) { deviceSettings in
                    settingsStore.apply(deviceSettings: deviceSettings)
                }
                .onChange(of: scenePhase) { _, newPhase in
                    if newPhase == .active {
                        // Best-effort Notifications relay path: drain
                        // anything the Share Extension queued while this
                        // app wasn't running (see
                        // Notifications/SharedNotificationStore.swift).
                        notificationRelay.drainSharedQueue()
                    }
                }
        }
    }
}
