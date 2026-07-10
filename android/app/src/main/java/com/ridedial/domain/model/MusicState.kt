@file:OptIn(ExperimentalSerializationApi::class)

package com.ridedial.domain.model

import kotlinx.serialization.EncodeDefault
import kotlinx.serialization.ExperimentalSerializationApi
import kotlinx.serialization.Serializable

/**
 * Mirrors BLE_PROTOCOL.md §3.4 — Music Control characteristic, the
 * "nowPlaying" shape. Sent Device→Phone on track-change notify and as the
 * Read response, and Phone→Device (write) whenever the phone-side player
 * state changes so firmware can render the music row.
 *
 * `type` must always be on the wire even though it has a default value —
 * [com.ridedial.ble.codec.MusicControlCodec] uses it to discriminate this
 * shape from [MusicCommand] on decode, and the shared [rideDialJson][com.ridedial.ble.codec.rideDialJson]
 * config has `encodeDefaults = false` (needed for partial Settings writes),
 * so this field opts back in explicitly.
 */
@Serializable
data class MusicNowPlaying(
    @EncodeDefault(EncodeDefault.Mode.ALWAYS) val type: String = "nowPlaying",
    val track: String? = null,
    val artist: String? = null,
    val album: String? = null,
    val isPlaying: Boolean? = null,
    val volume: Int? = null,
    val source: String? = null,
)

/** Wire values for [MusicNowPlaying.source]. */
enum class MusicSource(val wire: String) {
    SPOTIFY("spotify"),
    APPLE_MUSIC("apple_music"),
    YOUTUBE_MUSIC("youtube_music"),
    PHONE("phone");

    companion object {
        fun fromWire(value: String?): MusicSource? = entries.firstOrNull { it.wire == value }

        /** Best-effort classification from an Android media-session package name. */
        fun fromPackageName(packageName: String?): MusicSource = when {
            packageName == null -> PHONE
            packageName.contains("spotify", ignoreCase = true) -> SPOTIFY
            packageName.contains("youtube", ignoreCase = true) -> YOUTUBE_MUSIC
            packageName.contains("apple", ignoreCase = true) -> APPLE_MUSIC
            else -> PHONE
        }
    }
}

/**
 * Mirrors BLE_PROTOCOL.md §3.4 — Music Control "command" shape. Always
 * Device→Phone (device button press), delivered via notify. The phone acts
 * on it against the active OS `MediaController`.
 */
@Serializable
data class MusicCommand(
    @EncodeDefault(EncodeDefault.Mode.ALWAYS) val type: String = "command",
    val action: String,
    val value: Int? = null,
)

/** Wire values for [MusicCommand.action]. */
enum class MusicAction(val wire: String) {
    PLAY("play"),
    PAUSE("pause"),
    NEXT("next"),
    PREVIOUS("previous"),
    VOLUME("volume");

    companion object {
        fun fromWire(value: String?): MusicAction? = entries.firstOrNull { it.wire == value }
    }
}

/** Discriminated union of everything that can arrive on the Music Control characteristic. */
sealed interface MusicMessage {
    data class NowPlaying(val payload: MusicNowPlaying) : MusicMessage
    data class Command(val payload: MusicCommand) : MusicMessage
    data class Unknown(val rawType: String?) : MusicMessage
}
