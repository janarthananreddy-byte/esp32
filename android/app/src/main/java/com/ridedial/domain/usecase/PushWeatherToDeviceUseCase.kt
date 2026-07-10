package com.ridedial.domain.usecase

import com.ridedial.weather.WeatherSyncManager
import javax.inject.Inject

/** Manual "refresh weather now" action, e.g. from Settings. Periodic pushes are [WeatherSyncManager.start]. */
class PushWeatherToDeviceUseCase @Inject constructor(
    private val weatherSyncManager: WeatherSyncManager,
) {
    suspend operator fun invoke(): Boolean = weatherSyncManager.pushNow()
}
