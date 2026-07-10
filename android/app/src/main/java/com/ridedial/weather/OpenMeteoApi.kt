package com.ridedial.weather

import retrofit2.http.GET
import retrofit2.http.Query

/** https://api.open-meteo.com/v1/forecast — free, no API key required. */
interface OpenMeteoApi {
    @GET("v1/forecast")
    suspend fun getCurrentWeather(
        @Query("latitude") latitude: Double,
        @Query("longitude") longitude: Double,
        @Query("current") current: String = "temperature_2m,weather_code,relative_humidity_2m,wind_speed_10m",
        @Query("timezone") timezone: String = "auto",
    ): OpenMeteoResponse
}
