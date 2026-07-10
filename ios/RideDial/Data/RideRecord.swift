import Foundation
import SwiftData

/// SwiftData model for a completed ride, persisted locally on the phone.
/// Summary fields are populated from `RideSnapshot` values observed over
/// BLE during a ride; the route (`points`) is recorded independently via
/// the phone's own CoreLocation (see `RideLocationRecorder`), since
/// docs/ARCHITECTURE.md notes the head unit's GPS module is optional and
/// "not guaranteed wired up" — the phone is the reliable source of route
/// geometry for the Ride History map.
@Model
final class RideRecord {
    @Attribute(.unique) var id: UUID
    var date: Date
    var distanceKm: Double
    var avgSpeedKmh: Double
    var maxSpeedKmh: Double
    var durationSec: Int
    var calories: Int

    @Relationship(deleteRule: .cascade, inverse: \RidePointRecord.ride)
    var points: [RidePointRecord] = []

    init(
        id: UUID = UUID(),
        date: Date = Date(),
        distanceKm: Double,
        avgSpeedKmh: Double,
        maxSpeedKmh: Double,
        durationSec: Int,
        calories: Int
    ) {
        self.id = id
        self.date = date
        self.distanceKm = distanceKm
        self.avgSpeedKmh = avgSpeedKmh
        self.maxSpeedKmh = maxSpeedKmh
        self.durationSec = durationSec
        self.calories = calories
    }
}

/// A single recorded GPS fix along a ride's route, used to draw the
/// polyline overlay on the Ride History detail map
/// (Views/RideHistory/RidePolylineMapView.swift). Stored as plain
/// lat/lon doubles rather than `CLLocationCoordinate2D` directly, since
/// that struct isn't `Codable`/persistable by SwiftData.
@Model
final class RidePointRecord {
    var latitude: Double
    var longitude: Double
    var timestamp: Date
    var sequence: Int
    var ride: RideRecord?

    init(latitude: Double, longitude: Double, timestamp: Date, sequence: Int) {
        self.latitude = latitude
        self.longitude = longitude
        self.timestamp = timestamp
        self.sequence = sequence
    }
}
