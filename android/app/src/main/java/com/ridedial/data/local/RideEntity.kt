package com.ridedial.data.local

import androidx.room.Entity
import androidx.room.PrimaryKey

/**
 * One completed ride summary, per ARCHITECTURE.md ("Room database for ride
 * history (entity fields matching docs: date, distance, avgSpeed, maxSpeed,
 * duration, calories...)"). Populated from the final [com.ridedial.domain.model.RideSnapshot]
 * (`state == "idle"`) received when a ride ends, see docs/diagrams.md "Ride
 * Recording Sequence".
 */
@Entity(tableName = "rides")
data class RideEntity(
    @PrimaryKey(autoGenerate = true) val id: Long = 0,
    /** Ride start time, epoch millis. */
    val date: Long,
    val distanceKm: Double,
    val avgSpeedKmh: Double,
    val maxSpeedKmh: Double,
    val durationSec: Long,
    val calories: Int,
    val units: String = "metric",
)
