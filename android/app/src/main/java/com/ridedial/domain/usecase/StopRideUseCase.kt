package com.ridedial.domain.usecase

import com.ridedial.data.local.RideEntity
import com.ridedial.data.local.RidePointEntity
import com.ridedial.data.location.LocationSample
import com.ridedial.data.repository.RideHistoryRepository
import com.ridedial.domain.model.RideSnapshot
import javax.inject.Inject

/**
 * Persists a completed ride: the final [RideSnapshot] (received when
 * firmware reports `state == "idle"` after a ride, see docs/diagrams.md
 * "Ride Recording Sequence") plus the phone-GPS route recorded via
 * [StartRideUseCase].
 */
class StopRideUseCase @Inject constructor(
    private val rideHistoryRepository: RideHistoryRepository,
) {
    suspend operator fun invoke(finalSnapshot: RideSnapshot, route: List<LocationSample>): Long {
        val durationSec = finalSnapshot.tripTimeSec ?: 0L
        val startMillis = System.currentTimeMillis() - durationSec * 1000
        val ride = RideEntity(
            date = startMillis,
            distanceKm = finalSnapshot.distance ?: 0.0,
            avgSpeedKmh = finalSnapshot.avgSpeed ?: 0.0,
            maxSpeedKmh = finalSnapshot.maxSpeed ?: 0.0,
            durationSec = durationSec,
            calories = finalSnapshot.calories ?: 0,
            units = finalSnapshot.units ?: "metric",
        )
        val points = route.mapIndexed { index, sample ->
            RidePointEntity(rideId = 0, sequence = index, lat = sample.lat, lng = sample.lng, timestampMs = sample.timestampMs)
        }
        return rideHistoryRepository.saveRide(ride, points)
    }
}
