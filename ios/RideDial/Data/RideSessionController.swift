import Combine
import Foundation
import SwiftData

/// Bridges live `RideSnapshot` notifications (BLE_PROTOCOL.md §3.3, driven
/// by the device's own ride state machine — Start Ride is a head-unit
/// action, the phone only mirrors it) to local persistence: starts/stops
/// `RideLocationRecorder` on `idle -> riding` / `riding|paused -> idle`
/// transitions, and saves a `RideRecord` (with its recorded route) the
/// moment a ride ends.
///
/// This is a plain (non-actor-isolated) `ObservableObject` — deliberately,
/// so it can be constructed from `RideDialApp.init()`, which is not
/// `@MainActor`-isolated. It's safe without explicit isolation because
/// every call into it already happens on the main thread: `handle(_:)`
/// fires from a Combine `sink` on `bleManager.$rideSnapshot`, and that
/// publisher only ever emits from `RideDialBLEManager`'s delegate
/// callbacks, which CoreBluetooth guarantees run on the main queue
/// (`queue: nil` in `RideDialBLEManager.init`).
final class RideSessionController: ObservableObject {
    private let bleManager: RideDialBLEManager
    private let locationRecorder: RideLocationRecorder
    private var repository: RideHistoryRepository?
    private var cancellables = Set<AnyCancellable>()
    private var previousState: RideSnapshot.State?
    private var rideStartedAt: Date?

    init(bleManager: RideDialBLEManager, locationRecorder: RideLocationRecorder) {
        self.bleManager = bleManager
        self.locationRecorder = locationRecorder
        bleManager.$rideSnapshot
            .compactMap { $0 }
            .sink { [weak self] snapshot in self?.handle(snapshot) }
            .store(in: &cancellables)
    }

    /// Wired up once the SwiftData `ModelContext` is available from the
    /// environment (see RideDialApp.swift) — the controller is created
    /// before the `ModelContainer` in some launch orderings, so this is
    /// injected rather than required at init.
    func attach(modelContext: ModelContext) {
        repository = RideHistoryRepository(modelContext: modelContext)
    }

    private func handle(_ snapshot: RideSnapshot) {
        let state = snapshot.state
        defer { previousState = state }

        let wasRiding = previousState == .riding || previousState == .paused
        let isRiding = state == .riding || state == .paused

        if !wasRiding, isRiding {
            rideStartedAt = Date()
            locationRecorder.requestAuthorization()
            locationRecorder.start()
        } else if wasRiding, !isRiding {
            let route = locationRecorder.stop()
            guard let repository, let startedAt = rideStartedAt else { return }
            repository.saveRide(
                distanceKm: snapshot.distance ?? 0,
                avgSpeedKmh: snapshot.avgSpeed ?? 0,
                maxSpeedKmh: snapshot.maxSpeed ?? 0,
                durationSec: snapshot.tripTimeSec ?? 0,
                calories: snapshot.calories ?? 0,
                route: route,
                startedAt: startedAt
            )
            rideStartedAt = nil
        }
    }
}
