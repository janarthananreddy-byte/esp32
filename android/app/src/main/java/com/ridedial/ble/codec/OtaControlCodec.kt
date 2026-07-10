package com.ridedial.ble.codec

import com.ridedial.domain.model.OtaBeginRequest
import com.ridedial.domain.model.OtaControlEvent
import com.ridedial.domain.model.OtaSimpleAction
import kotlinx.serialization.SerializationException

/**
 * Codec for BLE_PROTOCOL.md §3.9 — OTA Control (Write/Notify, bidirectional
 * JSON envelope; the OTA Data characteristic itself is raw binary, see
 * [com.ridedial.ota.OtaManager]).
 */
object OtaControlCodec {
    fun encodeBegin(request: OtaBeginRequest): ByteArray =
        rideDialJson.encodeToString(OtaBeginRequest.serializer(), request).toUtf8Bytes()

    fun encodeAction(action: OtaSimpleAction): ByteArray =
        rideDialJson.encodeToString(OtaSimpleAction.serializer(), action).toUtf8Bytes()

    fun decodeEvent(bytes: ByteArray?): OtaControlEvent? {
        val json = bytes.utf8OrNull() ?: return null
        return try {
            rideDialJson.decodeFromString(OtaControlEvent.serializer(), json)
        } catch (e: SerializationException) {
            null
        } catch (e: IllegalArgumentException) {
            null
        }
    }
}
