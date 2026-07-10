package com.ridedial.ble.codec

import com.ridedial.domain.model.MusicCommand
import com.ridedial.domain.model.MusicMessage
import com.ridedial.domain.model.MusicNowPlaying
import kotlinx.serialization.SerializationException
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.contentOrNull

/**
 * Codec for BLE_PROTOCOL.md §3.4 — Music Control (Read/Write/Notify,
 * bidirectional). Two payload shapes share the characteristic,
 * discriminated by the `type` field (`"nowPlaying"` vs `"command"`); we
 * peek at that field before picking a target data class rather than
 * relying on kotlinx.serialization's polymorphic support, since the OTA
 * Control characteristic uses a different discriminator key ("status") and
 * we want one Json config shared by every codec (see [rideDialJson]).
 */
object MusicControlCodec {

    fun decode(bytes: ByteArray?): MusicMessage? {
        val json = bytes.utf8OrNull() ?: return null
        val element = try {
            rideDialJson.parseToJsonElement(json) as? JsonObject ?: return null
        } catch (e: SerializationException) {
            return null
        }
        val type = element["type"]?.jsonPrimitive?.contentOrNull
        return try {
            when (type) {
                "nowPlaying" -> MusicMessage.NowPlaying(
                    rideDialJson.decodeFromJsonElement(MusicNowPlaying.serializer(), element),
                )
                "command" -> MusicMessage.Command(
                    rideDialJson.decodeFromJsonElement(MusicCommand.serializer(), element),
                )
                else -> MusicMessage.Unknown(type)
            }
        } catch (e: SerializationException) {
            null
        } catch (e: IllegalArgumentException) {
            null
        }
    }

    /** Phone→Device write, sent whenever the phone-side player state changes. */
    fun encodeNowPlaying(state: MusicNowPlaying): ByteArray =
        rideDialJson.encodeToString(MusicNowPlaying.serializer(), state).toUtf8Bytes()
}
