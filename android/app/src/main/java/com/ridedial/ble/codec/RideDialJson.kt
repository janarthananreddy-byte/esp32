package com.ridedial.ble.codec

import kotlinx.serialization.json.Json

/**
 * Single shared JSON configuration for every BLE characteristic codec.
 *
 * - `ignoreUnknownKeys`: firmware may emit fields a given app build doesn't
 *   know about yet (protocol is additive, see docs/FUTURE_EXTENSIONS.md).
 * - `explicitNulls = false` + `encodeDefaults = false`: an omitted field on
 *   encode means "don't change / not applicable" (critical for partial
 *   Settings writes, §3.6), and a missing field on decode becomes `null`
 *   rather than an error, matching §5 ("apps must treat any missing/absent
 *   field as unknown, not zero").
 */
internal val rideDialJson: Json = Json {
    ignoreUnknownKeys = true
    isLenient = true
    encodeDefaults = false
    explicitNulls = false
}

/** All JSON characteristics use compact UTF-8 JSON (BLE_PROTOCOL.md §2). */
internal fun ByteArray?.utf8OrNull(): String? = this?.toString(Charsets.UTF_8)

internal fun String.toUtf8Bytes(): ByteArray = toByteArray(Charsets.UTF_8)
