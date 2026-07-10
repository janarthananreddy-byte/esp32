package com.ridedial.domain.usecase

import com.ridedial.data.location.LocationSample
import com.ridedial.data.location.RideLocationTracker
import javax.inject.Inject
import kotlinx.coroutines.flow.Flow

/**
 * Begins recording phone-GPS samples for the ride-in-progress route map
 * (firmware doesn't emit GPS over BLE yet, see ARCHITECTURE.md). The
 * Dashboard ViewModel collects this alongside
 * [com.ridedial.ble.BleConnectionManager.rideData] while
 * `state == "riding"` and hands the accumulated list to [StopRideUseCase]
 * when the ride ends.
 */
class StartRideUseCase @Inject constructor(
    private val rideLocationTracker: RideLocationTracker,
) {
    operator fun invoke(): Flow<LocationSample> = rideLocationTracker.locationUpdates()
}
