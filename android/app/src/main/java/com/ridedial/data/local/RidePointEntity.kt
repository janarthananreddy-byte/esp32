package com.ridedial.data.local

import androidx.room.Entity
import androidx.room.ForeignKey
import androidx.room.Index
import androidx.room.PrimaryKey

/**
 * A single GPS sample recorded during a ride, for the Ride History detail
 * map (docs/ARCHITECTURE.md: "store a list of lat/lng samples per ride even
 * if GPS isn't wired to firmware yet"). Recorded from the phone's own
 * location provider by [com.ridedial.domain.usecase.StartRideUseCase] while
 * a ride is active — the firmware doesn't currently emit GPS over BLE (see
 * RideSnapshot's reserved-but-unused `elevationM`; a future firmware GPS
 * module could add lat/lng fields the same way).
 */
@Entity(
    tableName = "ride_points",
    foreignKeys = [
        ForeignKey(
            entity = RideEntity::class,
            parentColumns = ["id"],
            childColumns = ["rideId"],
            onDelete = ForeignKey.CASCADE,
        ),
    ],
    indices = [Index("rideId")],
)
data class RidePointEntity(
    @PrimaryKey(autoGenerate = true) val id: Long = 0,
    val rideId: Long,
    val sequence: Int,
    val lat: Double,
    val lng: Double,
    val timestampMs: Long,
)
