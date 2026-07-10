package com.ridedial.domain.model

import kotlinx.serialization.Serializable

/**
 * Mirrors BLE_PROTOCOL.md §3.7 — Weather characteristic (Write only,
 * Phone→Device). `condition`/`icon` are always one of `sunny | cloudy | rainy`
 * (maps 1:1 to the three ring-screen weather glyphs).
 */
@Serializable
data class WeatherPayload(
    val temperature: Int,
    val condition: String,
    val icon: String,
    val humidity: Int? = null,
    val windKph: Double? = null,
)

/** Wire values for [WeatherPayload.condition] / [WeatherPayload.icon]. */
enum class WeatherCondition(val wire: String) {
    SUNNY("sunny"),
    CLOUDY("cloudy"),
    RAINY("rainy"),
}
