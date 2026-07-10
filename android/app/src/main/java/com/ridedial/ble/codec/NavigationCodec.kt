package com.ridedial.ble.codec

import com.ridedial.domain.model.NavState

/** Codec for BLE_PROTOCOL.md §3.5 — Navigation (Write only, Phone→Device). */
object NavigationCodec {
    fun encode(state: NavState): ByteArray =
        rideDialJson.encodeToString(NavState.serializer(), state).toUtf8Bytes()
}
