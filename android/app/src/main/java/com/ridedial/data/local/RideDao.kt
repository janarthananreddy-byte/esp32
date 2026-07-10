package com.ridedial.data.local

import androidx.room.Dao
import androidx.room.Insert
import androidx.room.Query
import androidx.room.Transaction
import kotlinx.coroutines.flow.Flow

@Dao
interface RideDao {
    @Insert
    suspend fun insertRide(ride: RideEntity): Long

    @Insert
    suspend fun insertPoints(points: List<RidePointEntity>)

    @Query("SELECT * FROM rides ORDER BY date DESC")
    fun observeRides(): Flow<List<RideEntity>>

    @Transaction
    @Query("SELECT * FROM rides WHERE id = :rideId")
    suspend fun getRideWithPoints(rideId: Long): RideWithPoints?

    @Query("SELECT * FROM rides ORDER BY date DESC LIMIT 1")
    suspend fun getLastRide(): RideEntity?

    @Query("DELETE FROM rides WHERE id = :rideId")
    suspend fun deleteRide(rideId: Long)
}
