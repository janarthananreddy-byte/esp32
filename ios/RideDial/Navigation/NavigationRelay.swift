import Foundation

/// Turn-by-turn relay for the Navigation characteristic
/// (BLE_PROTOCOL.md §3.5, Phone→Device write only).
///
/// Platform limitation (documented honestly): there is no public iOS API
/// for a third-party app to intercept Apple Maps' or Google Maps' own
/// turn-by-turn guidance. Apple does not expose driving/cycling directions
/// events to other apps, and Google Maps does not publish an SDK callback
/// for consumption by unrelated apps either. So this is *not* a live Maps
/// integration — it is a clean accept-and-relay API that a future input
/// source can call:
///   - a first-party RideDial routing engine (MapKit `MKDirections` driven
///     from within this app, which *does* get full turn-by-turn step data
///     since the route was requested by this app itself),
///   - CarPlay, if RideDial ever ships a CarPlay navigation scene (which
///     does receive turn events for routes it owns),
///   - or a manual test harness / Shortcuts automation during development.
final class NavigationRelay {
    private weak var bleManager: RideDialBLEManager?

    init(bleManager: RideDialBLEManager) {
        self.bleManager = bleManager
    }

    /// Pushes a turn-by-turn update to the head unit.
    func send(_ state: NavState) {
        bleManager?.writeNavigation(state)
    }

    /// Convenience for the common "next turn" case.
    func sendTurn(_ turn: NavState.Turn, distanceM: Int, street: String, eta: String? = nil, etaMinutes: Int? = nil) {
        send(NavState(active: true, nextTurn: turn, distanceM: distanceM, street: street, eta: eta, etaMinutes: etaMinutes))
    }

    /// Clears the nav overlay on the device: `{"active": false}`.
    func clear() {
        send(.cleared)
    }
}
