package com.ridedial.ble.codec

import com.ridedial.domain.model.RideSnapshot
import kotlinx.serialization.SerializationException

/** Codec for BLE_PROTOCOL.md §3.3 — Ride Data (Notify @ 1Hz, Device→Phone). */
object RideDataCodec {
    fun decode(bytes: ByteArray?): RideSnapshot? {
        val json = bytes.utf8OrNull() ?: return null
        return try {
            rideDialJson.decodeFromString(RideSnapshot.serializer(), json)
        } catch (e: SerializationException) {
            null
        } catch (e: IllegalArgumentException) {
            null
        }
    }
}
