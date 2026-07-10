package com.ridedial.data.local

import androidx.room.Embedded
import androidx.room.Relation

/** A ride joined with its recorded route, for the Ride History detail/map screen. */
data class RideWithPoints(
    @Embedded val ride: RideEntity,
    @Relation(parentColumn = "id", entityColumn = "rideId")
    val points: List<RidePointEntity>,
)
