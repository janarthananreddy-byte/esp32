package com.ridedial.ble.codec

import com.ridedial.domain.model.RideDialSettings
import kotlinx.serialization.SerializationException

/**
 * Codec for BLE_PROTOCOL.md §3.6 — Settings (Read/Write/Notify,
 * bidirectional). The device is the source of truth; the app writes a
 * partial or full [RideDialSettings] object (null fields are omitted from
 * the wire payload by [rideDialJson]'s `encodeDefaults = false` /
 * `explicitNulls = false`) and firmware notifies the merged full object
 * back, debounced 250ms.
 */
object SettingsCodec {
    fun decode(bytes: ByteArray?): RideDialSettings? {
        val json = bytes.utf8OrNull() ?: return null
        return try {
            rideDialJson.decodeFromString(RideDialSettings.serializer(), json)
        } catch (e: SerializationException) {
            null
        } catch (e: IllegalArgumentException) {
            null
        }
    }

    /** Encodes only the non-null fields of [settings] as a partial (or full) update. */
    fun encode(settings: RideDialSettings): ByteArray =
        rideDialJson.encodeToString(RideDialSettings.serializer(), settings).toUtf8Bytes()
}
