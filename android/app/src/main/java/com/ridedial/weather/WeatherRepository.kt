package com.ridedial.weather

import android.util.Log
import com.ridedial.data.location.LocationSample
import com.ridedial.data.location.RideLocationTracker
import com.ridedial.domain.model.WeatherPayload
import java.io.IOException
import javax.inject.Inject
import javax.inject.Singleton
import kotlin.math.roundToInt

/** Fetches current conditions from Open-Meteo and maps them to the BLE Weather payload shape. */
@Singleton
class WeatherRepository @Inject constructor(
    private val api: OpenMeteoApi,
    private val locationTracker: RideLocationTracker,
) {
    suspend fun fetchCurrentWeather(): WeatherPayload? {
        val location = locationTracker.lastKnownLocation() ?: FALLBACK_LOCATION
        return try {
            val response = api.getCurrentWeather(location.lat, location.lng)
            val current = response.current ?: return null
            val temperature = current.temperatureC?.roundToInt() ?: return null
            val condition = WeatherCodeMapper.toCondition(current.weatherCode)
            WeatherPayload(
                temperature = temperature,
                condition = condition.wire,
                icon = condition.wire,
                humidity = current.humidityPercent,
                windKph = current.windKph,
            )
        } catch (e: IOException) {
            Log.w(TAG, "Weather fetch failed", e)
            null
        } catch (e: retrofit2.HttpException) {
            Log.w(TAG, "Weather fetch HTTP error", e)
            null
        }
    }

    companion object {
        private const val TAG = "WeatherRepository"

        // Used only when the phone has no location fix yet (e.g. GPS still
        // acquiring, or location permission denied) so the periodic push in
        // WeatherSyncManager still has something reasonable to send rather
        // than skipping the tick entirely. San Francisco, arbitrary default.
        private val FALLBACK_LOCATION = LocationSample(lat = 37.7749, lng = -122.4194, timestampMs = 0L)
    }
}
