package com.ridedial.data.repository

import com.ridedial.data.local.RideDao
import com.ridedial.data.local.RideEntity
import com.ridedial.data.local.RidePointEntity
import com.ridedial.data.local.RideWithPoints
import javax.inject.Inject
import javax.inject.Singleton
import kotlinx.coroutines.flow.Flow

/** Room-backed ride history: past ride summaries plus their recorded GPS route. */
@Singleton
class RideHistoryRepository @Inject constructor(
    private val rideDao: RideDao,
) {
    fun observeRides(): Flow<List<RideEntity>> = rideDao.observeRides()

    suspend fun getRideDetail(rideId: Long): RideWithPoints? = rideDao.getRideWithPoints(rideId)

    suspend fun getLastRide(): RideEntity? = rideDao.getLastRide()

    /** Persists a completed ride and its recorded route in one call. */
    suspend fun saveRide(ride: RideEntity, points: List<RidePointEntity>): Long {
        val rideId = rideDao.insertRide(ride)
        if (points.isNotEmpty()) {
            rideDao.insertPoints(points.map { it.copy(rideId = rideId) })
        }
        return rideId
    }

    suspend fun deleteRide(rideId: Long) = rideDao.deleteRide(rideId)
}
