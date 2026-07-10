package com.ridedial.ble.codec

import com.ridedial.domain.model.PhoneNotification

/** Codec for BLE_PROTOCOL.md §3.8 — Phone Notifications (Write only, Phone→Device). */
object NotificationCodec {
    fun encode(notification: PhoneNotification): ByteArray =
        rideDialJson.encodeToString(PhoneNotification.serializer(), notification).toUtf8Bytes()
}
