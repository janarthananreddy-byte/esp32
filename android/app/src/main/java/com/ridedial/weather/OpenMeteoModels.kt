package com.ridedial.weather

import kotlinx.serialization.SerialName
import kotlinx.serialization.Serializable

/** Minimal DTOs for https://api.open-meteo.com/v1/forecast `current=` response (no API key required). */
@Serializable
data class OpenMeteoResponse(
    val current: OpenMeteoCurrent? = null,
)

@Serializable
data class OpenMeteoCurrent(
    @SerialName("temperature_2m") val temperatureC: Double? = null,
    @SerialName("weather_code") val weatherCode: Int? = null,
    @SerialName("relative_humidity_2m") val humidityPercent: Int? = null,
    @SerialName("wind_speed_10m") val windKph: Double? = null,
)
