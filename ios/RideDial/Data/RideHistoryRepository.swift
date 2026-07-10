import CoreLocation
import Foundation
import SwiftData

/// Thin wrapper around a SwiftData `ModelContext` for the "finish a ride"
/// write path, which needs to persist the ride summary and its recorded
/// route points in one transaction. Simple reads (list, delete) are done
/// directly from views via `@Query`/`@Environment(\.modelContext)`; this
/// repository exists for the multi-object write. Not `@MainActor`-isolated
/// on purpose (its only caller, `RideSessionController`, is itself a
/// plain class constructed from `RideDialApp.init()` — see that type's
/// doc comment for why); `ModelContext` itself is not thread-safe, so all
/// current call sites keep this on the main thread by convention rather
/// than by compiler-enforced isolation.
final class RideHistoryRepository {
    private let modelContext: ModelContext

    init(modelContext: ModelContext) {
        self.modelContext = modelContext
    }

    @discardableResult
    func saveRide(
        distanceKm: Double,
        avgSpeedKmh: Double,
        maxSpeedKmh: Double,
        durationSec: Int,
        calories: Int,
        route: [RecordedRoutePoint],
        startedAt: Date
    ) -> RideRecord {
        let ride = RideRecord(
            date: startedAt,
            distanceKm: distanceKm,
            avgSpeedKmh: avgSpeedKmh,
            maxSpeedKmh: maxSpeedKmh,
            durationSec: durationSec,
            calories: calories
        )
        modelContext.insert(ride)
        for (index, point) in route.enumerated() {
            let record = RidePointRecord(
                latitude: point.coordinate.latitude,
                longitude: point.coordinate.longitude,
                timestamp: point.timestamp,
                sequence: index
            )
            record.ride = ride
            modelContext.insert(record)
        }
        try? modelContext.save()
        return ride
    }

    func deleteRide(_ ride: RideRecord) {
        modelContext.delete(ride)
        try? modelContext.save()
    }
}
