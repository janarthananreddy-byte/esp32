package com.ridedial.ble.codec

import com.ridedial.domain.model.WeatherPayload

/** Codec for BLE_PROTOCOL.md §3.7 — Weather (Write only, Phone→Device). */
object WeatherCodec {
    fun encode(payload: WeatherPayload): ByteArray =
        rideDialJson.encodeToString(WeatherPayload.serializer(), payload).toUtf8Bytes()
}
