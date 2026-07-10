package com.ridedial.ble.codec

import com.ridedial.domain.model.BatteryStatus
import kotlinx.serialization.SerializationException

/** Codec for BLE_PROTOCOL.md §3.2 — Battery (Read + Notify, Device→Phone). */
object BatteryCodec {
    fun decode(bytes: ByteArray?): BatteryStatus? {
        val json = bytes.utf8OrNull() ?: return null
        return try {
            rideDialJson.decodeFromString(BatteryStatus.serializer(), json)
        } catch (e: SerializationException) {
            null
        } catch (e: IllegalArgumentException) {
            null
        }
    }
}
