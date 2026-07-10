package com.ridedial.domain.model

import kotlinx.serialization.Serializable

/**
 * Mirrors BLE_PROTOCOL.md §3.3 — Ride Data characteristic (Notify @ 1Hz
 * while riding, Device→Phone). This is the *superset* field set firmware
 * actually emits (the doc's "canonical example" is a subset for
 * illustration only — we always decode the full shape and let unused
 * fields go unused).
 *
 * `cadence`/`heartRate`/`elevationM` are reserved fields that stay null
 * until those sensor types ship (see docs/FUTURE_EXTENSIONS.md) — modeled
 * as nullable so the UI can hide them rather than render a false zero.
 */
@Serializable
data class RideSnapshot(
    val state: String? = null,
    val speed: Double? = null,
    val avgSpeed: Double? = null,
    val maxSpeed: Double? = null,
    val distance: Double? = null,
    val distanceRemaining: Double? = null,
    val tripTimeSec: Long? = null,
    val movingTimeSec: Long? = null,
    val segmentElapsedSec: Long? = null,
    val calories: Int? = null,
    val cadence: Int? = null,
    val heartRate: Int? = null,
    val elevationM: Double? = null,
    val battery: Int? = null,
    val temperature: Double? = null,
    val weather: String? = null,
    val music: String? = null,
    val artist: String? = null,
    val units: String? = null,
    val lastKmCrossed: Int? = null,
    val timestamp: Long? = null,
) {
    val rideState: RideState get() = RideState.fromWire(state)
}

/** Wire values for [RideSnapshot.state]: `idle | riding | paused`. */
enum class RideState {
    IDLE,
    RIDING,
    PAUSED,
    UNKNOWN;

    companion object {
        fun fromWire(value: String?): RideState = when (value) {
            "idle" -> IDLE
            "riding" -> RIDING
            "paused" -> PAUSED
            else -> UNKNOWN
        }
    }
}
