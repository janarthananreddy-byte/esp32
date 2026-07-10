package com.ridedial.domain.model

import kotlinx.serialization.Serializable

/**
 * Mirrors BLE_PROTOCOL.md §3.6 — Settings characteristic (Read/Write/Notify,
 * bidirectional). The device is the source of truth: the app writes a
 * partial or full object to change settings, firmware merges by key and
 * notifies the full merged object back to every connected client.
 *
 * All fields are nullable so a partial write only serializes the keys
 * actually being changed (see [com.ridedial.ble.codec.SettingsCodec]) and a
 * partial/absent field on decode is treated as "unknown," never a zero.
 */
@Serializable
data class RideDialSettings(
    val theme: String? = null,
    val brightness: Int? = null,
    val units: String? = null,
    val clockFormat: String? = null,
    val autoSleepSec: Int? = null,
    val screenTimeoutSec: Int? = null,
    val accentColor: String? = null,
    val nightMode: String? = null,
    val bluetoothEnabled: Boolean? = null,
) {
    /** True if this instance has at least one non-null field to write. */
    fun isEmpty(): Boolean = theme == null && brightness == null && units == null &&
        clockFormat == null && autoSleepSec == null && screenTimeoutSec == null &&
        accentColor == null && nightMode == null && bluetoothEnabled == null
}
