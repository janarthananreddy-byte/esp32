package com.ridedial.weather

import com.ridedial.ble.BleConnectionManager
import com.ridedial.data.prefs.SettingsDataStore
import javax.inject.Inject
import javax.inject.Singleton
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch

/**
 * Periodically fetches current weather and pushes it to the device over
 * BLE (Weather characteristic, write-only, §3.7). Started by
 * [com.ridedial.ble.RideDialBleService] whenever the connection state is
 * `Connected`, stopped on disconnect.
 */
@Singleton
class WeatherSyncManager @Inject constructor(
    private val weatherRepository: WeatherRepository,
    private val bleConnectionManager: BleConnectionManager,
    private val settingsDataStore: SettingsDataStore,
) {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Default)
    private var job: Job? = null

    fun start() {
        if (job?.isActive == true) return
        job = scope.launch {
            while (isActive) {
                val intervalMinutes = settingsDataStore.preferences.first().weatherPollMinutes.coerceAtLeast(1)
                val payload = weatherRepository.fetchCurrentWeather()
                if (payload != null) {
                    bleConnectionManager.writeWeather(payload)
                }
                delay(intervalMinutes * MINUTE_MS)
            }
        }
    }

    fun stop() {
        job?.cancel()
        job = null
    }

    /** Fires an out-of-band push immediately (e.g. "refresh now" from Settings). */
    suspend fun pushNow(): Boolean {
        val payload = weatherRepository.fetchCurrentWeather() ?: return false
        return bleConnectionManager.writeWeather(payload)
    }

    companion object {
        private const val MINUTE_MS = 60_000L
    }
}
