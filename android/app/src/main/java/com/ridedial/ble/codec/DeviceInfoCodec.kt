package com.ridedial.ble.codec

import com.ridedial.domain.model.DeviceInfo
import kotlinx.serialization.SerializationException

/** Codec for BLE_PROTOCOL.md §3.1 — Device Info (Read only, Device→Phone). */
object DeviceInfoCodec {
    fun decode(bytes: ByteArray?): DeviceInfo? {
        val json = bytes.utf8OrNull() ?: return null
        return try {
            rideDialJson.decodeFromString(DeviceInfo.serializer(), json)
        } catch (e: SerializationException) {
            null
        } catch (e: IllegalArgumentException) {
            null
        }
    }
}
