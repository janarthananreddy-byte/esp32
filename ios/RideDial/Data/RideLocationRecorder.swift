import CoreLocation
import Foundation

/// One recorded GPS fix, timestamped, ready to persist as a `RidePointRecord`.
struct RecordedRoutePoint {
    let coordinate: CLLocationCoordinate2D
    let timestamp: Date
}

/// Records GPS points for the duration of a ride using the phone's own
/// CoreLocation, independent of the head unit's optional/unwired GPS
/// module. This gives Ride History a reliable route to draw even on
/// hardware without a GPS chip; if the firmware later gains a wired GPS
/// module, its fixes flow through `RideSnapshot` instead and this recorder
/// simply becomes redundant/optional, not something to remove outright.
///
/// Threading note: `CLLocationManager` delivers delegate callbacks on the
/// thread its `start*` method was called from (main, in our usage), so
/// `@Published` properties are mutated directly here with no additional
/// hopping.
final class RideLocationRecorder: NSObject, ObservableObject, CLLocationManagerDelegate {
    @Published private(set) var isRecording = false
    @Published private(set) var points: [RecordedRoutePoint] = []
    @Published private(set) var authorizationStatus: CLAuthorizationStatus

    private let locationManager = CLLocationManager()

    override init() {
        authorizationStatus = CLLocationManager().authorizationStatus
        super.init()
        locationManager.delegate = self
        locationManager.desiredAccuracy = kCLLocationAccuracyBest
        locationManager.activityType = .fitness
        locationManager.distanceFilter = 5 // meters
        authorizationStatus = locationManager.authorizationStatus
    }

    func requestAuthorization() {
        locationManager.requestWhenInUseAuthorization()
    }

    func start() {
        points.removeAll()
        isRecording = true
        locationManager.allowsBackgroundLocationUpdates = backgroundUpdatesAvailable
        locationManager.startUpdatingLocation()
    }

    @discardableResult
    func stop() -> [RecordedRoutePoint] {
        isRecording = false
        locationManager.stopUpdatingLocation()
        return points
    }

    private var backgroundUpdatesAvailable: Bool {
        // Only valid if the app has the "location" background mode AND
        // Always/WhenInUse authorization that supports background
        // delivery; guarded defensively since we only request
        // when-in-use by default (see Info.plist).
        (Bundle.main.object(forInfoDictionaryKey: "UIBackgroundModes") as? [String])?.contains("location") == true
            && authorizationStatus == .authorizedAlways
    }

    func locationManagerDidChangeAuthorization(_ manager: CLLocationManager) {
        authorizationStatus = manager.authorizationStatus
    }

    func locationManager(_ manager: CLLocationManager, didUpdateLocations locations: [CLLocation]) {
        guard isRecording else { return }
        for location in locations where location.horizontalAccuracy >= 0 {
            points.append(RecordedRoutePoint(coordinate: location.coordinate, timestamp: location.timestamp))
        }
    }
}
