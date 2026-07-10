import Combine
import CoreLocation
import Foundation

/// Periodically fetches weather for the phone's current location from
/// Open-Meteo and pushes it to the head unit over the Weather
/// characteristic (BLE_PROTOCOL.md §3.7, Phone→Device write only, on a
/// timer — `SettingsStore.weatherRefreshIntervalMin` controls the
/// cadence).
///
/// Threading: `CLLocationManagerDelegate` callbacks land on the thread
/// this manager was started from (main, in our usage), so
/// `didUpdateLocations` mutates state directly. `refresh()` performs an
/// `async` network call; since this class is a plain (non-actor-isolated)
/// `ObservableObject` — deliberately, so it can be constructed from
/// `RideDialApp.init()`, which is not itself `@MainActor`-isolated — the
/// `@Published` mutation after the `await` is wrapped in
/// `MainActor.run { }` rather than relying on class-level `@MainActor`
/// isolation.
final class WeatherService: NSObject, ObservableObject {
    @Published private(set) var latestPayload: WeatherPayload?
    @Published private(set) var lastError: String?

    private let client = OpenMeteoClient()
    private let locationManager = CLLocationManager()
    private weak var bleManager: RideDialBLEManager?
    private var timer: Timer?
    private var lastLocation: CLLocation?

    init(bleManager: RideDialBLEManager) {
        self.bleManager = bleManager
        super.init()
        locationManager.delegate = self
        locationManager.desiredAccuracy = kCLLocationAccuracyKilometer
    }

    func start(intervalMinutes: Int) {
        locationManager.requestWhenInUseAuthorization()
        locationManager.startUpdatingLocation()
        scheduleTimer(intervalMinutes: intervalMinutes)
        Task { await refresh() }
    }

    func stop() {
        timer?.invalidate()
        timer = nil
        locationManager.stopUpdatingLocation()
    }

    func scheduleTimer(intervalMinutes: Int) {
        timer?.invalidate()
        let interval = max(5, intervalMinutes) * 60
        timer = Timer.scheduledTimer(withTimeInterval: TimeInterval(interval), repeats: true) { [weak self] _ in
            Task { await self?.refresh() }
        }
    }

    func refresh() async {
        guard let location = lastLocation ?? locationManager.location else { return }
        do {
            let result = try await client.fetch(latitude: location.coordinate.latitude, longitude: location.coordinate.longitude)
            let payload = WeatherPayload(
                temperature: Int(result.temperatureC.rounded()),
                condition: result.condition,
                icon: result.condition,
                humidity: result.humidityPercent,
                windKph: result.windKph
            )
            await MainActor.run {
                latestPayload = payload
                bleManager?.writeWeather(payload)
            }
        } catch {
            let message = error.localizedDescription
            await MainActor.run { lastError = message }
        }
    }
}

extension WeatherService: CLLocationManagerDelegate {
    func locationManager(_ manager: CLLocationManager, didUpdateLocations locations: [CLLocation]) {
        guard let last = locations.last else { return }
        lastLocation = last
    }
}
