package com.ridedial.weather

import com.ridedial.domain.model.WeatherCondition

/**
 * Maps Open-Meteo's WMO weather codes
 * (https://open-meteo.com/en/docs, "WMO Weather interpretation codes") to
 * the three glyphs BLE_PROTOCOL.md §3.7 supports: `sunny | cloudy | rainy`.
 * There's no snow bucket in the device protocol, so snow codes fold into
 * "rainy" (closest visual/precipitation match) — see the comment on
 * [toCondition].
 */
object WeatherCodeMapper {

    fun toCondition(weatherCode: Int?): WeatherCondition = when (weatherCode) {
        0, 1 -> WeatherCondition.SUNNY // clear sky, mainly clear
        2, 3 -> WeatherCondition.CLOUDY // partly cloudy, overcast
        45, 48 -> WeatherCondition.CLOUDY // fog
        51, 53, 55, 56, 57 -> WeatherCondition.RAINY // drizzle (incl. freezing)
        61, 63, 65, 66, 67 -> WeatherCondition.RAINY // rain (incl. freezing)
        71, 73, 75, 77 -> WeatherCondition.RAINY // snow fall / grains — no device snow glyph, closest is rainy
        80, 81, 82 -> WeatherCondition.RAINY // rain showers
        85, 86 -> WeatherCondition.RAINY // snow showers — see note above
        95, 96, 99 -> WeatherCondition.RAINY // thunderstorm
        else -> WeatherCondition.CLOUDY // unknown code: safest visual default
    }
}
