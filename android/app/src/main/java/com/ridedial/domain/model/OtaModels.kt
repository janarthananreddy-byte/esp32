@file:OptIn(ExperimentalSerializationApi::class)

package com.ridedial.domain.model

import kotlinx.serialization.EncodeDefault
import kotlinx.serialization.ExperimentalSerializationApi
import kotlinx.serialization.Serializable

/**
 * Mirrors BLE_PROTOCOL.md §3.9 — OTA Control characteristic, Phone→Device
 * `{"action":"begin", ...}` frame. `action` must always be on the wire (see
 * [com.ridedial.domain.model.MusicNowPlaying] doc comment for why the
 * `encodeDefaults = false` shared JSON config needs this opt-in per field).
 */
@Serializable
data class OtaBeginRequest(
    @EncodeDefault(EncodeDefault.Mode.ALWAYS) val action: String = "begin",
    val sizeBytes: Long,
    val sha256: String,
    val version: String,
)

/** Phone→Device `{"action":"abort"}` / `{"action":"commit"}` frames. */
@Serializable
data class OtaSimpleAction(val action: String) {
    companion object {
        fun abort() = OtaSimpleAction("abort")
        fun commit() = OtaSimpleAction("commit")
    }
}

/**
 * Mirrors BLE_PROTOCOL.md §3.9 — OTA Control characteristic, Device→Phone
 * progress/result notify frames:
 * `{"status":"receiving","progressPct":42}`, `{"status":"verifying"}`,
 * `{"status":"success","version":"1.3.0"}`, `{"status":"error","code":"..."}`.
 */
@Serializable
data class OtaControlEvent(
    val status: String? = null,
    val progressPct: Int? = null,
    val version: String? = null,
    val code: String? = null,
)

enum class OtaStatus(val wire: String) {
    RECEIVING("receiving"),
    VERIFYING("verifying"),
    SUCCESS("success"),
    ERROR("error");

    companion object {
        fun fromWire(value: String?): OtaStatus? = entries.firstOrNull { it.wire == value }
    }
}
