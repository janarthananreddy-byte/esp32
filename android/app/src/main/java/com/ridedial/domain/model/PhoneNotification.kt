@file:OptIn(ExperimentalSerializationApi::class)

package com.ridedial.domain.model

import kotlinx.serialization.EncodeDefault
import kotlinx.serialization.ExperimentalSerializationApi
import kotlinx.serialization.Serializable

/**
 * Mirrors BLE_PROTOCOL.md §3.8 — Phone Notifications characteristic (Write
 * only, Phone→Device). For `type == "call"`, `title` is the caller
 * name/number and `body` is empty — `body` always appears on the wire
 * (even when `""`) rather than being omitted, matching the spec's literal
 * example shape.
 */
@Serializable
data class PhoneNotification(
    val type: String,
    val title: String,
    @EncodeDefault(EncodeDefault.Mode.ALWAYS) val body: String = "",
    val id: Long,
)

/** Wire values for [PhoneNotification.type]. */
enum class NotificationType(val wire: String) {
    CALL("call"),
    SMS("sms"),
    WHATSAPP("whatsapp"),
    TELEGRAM("telegram"),
    SIGNAL("signal"),
    MESSENGER("messenger"),
    EMAIL("email");

    companion object {
        fun fromWire(value: String?): NotificationType? = entries.firstOrNull { it.wire == value }
    }
}
