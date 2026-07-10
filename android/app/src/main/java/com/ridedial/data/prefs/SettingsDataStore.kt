package com.ridedial.data.prefs

import android.content.Context
import androidx.datastore.preferences.core.Preferences
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.intPreferencesKey
import androidx.datastore.preferences.core.stringPreferencesKey
import androidx.datastore.preferences.core.stringSetPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import dagger.hilt.android.qualifiers.ApplicationContext
import javax.inject.Inject
import javax.inject.Singleton
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.map

private val Context.dataStore by preferencesDataStore(name = "ridedial_preferences")

/** DataStore(Preferences)-backed store for [AppPreferences]. */
@Singleton
class SettingsDataStore @Inject constructor(
    @ApplicationContext private val context: Context,
) {
    private object Keys {
        val THEME = stringPreferencesKey("theme")
        val ACCENT_COLOR = stringPreferencesKey("accent_color")
        val UNITS = stringPreferencesKey("units")
        val CLOCK_FORMAT = stringPreferencesKey("clock_format")
        val LAST_DEVICE_ADDRESS = stringPreferencesKey("last_device_address")
        val ENABLED_NOTIFICATION_TYPES = stringSetPreferencesKey("enabled_notification_types")
        val WEATHER_POLL_MINUTES = intPreferencesKey("weather_poll_minutes")
        val OTA_MANIFEST_URL = stringPreferencesKey("ota_manifest_url")
    }

    val preferences: Flow<AppPreferences> = context.dataStore.data.map { prefs -> prefs.toAppPreferences() }

    private fun Preferences.toAppPreferences(): AppPreferences {
        val defaults = AppPreferences()
        return AppPreferences(
            theme = this[Keys.THEME] ?: defaults.theme,
            accentColor = this[Keys.ACCENT_COLOR] ?: defaults.accentColor,
            units = this[Keys.UNITS] ?: defaults.units,
            clockFormat = this[Keys.CLOCK_FORMAT] ?: defaults.clockFormat,
            lastDeviceAddress = this[Keys.LAST_DEVICE_ADDRESS],
            enabledNotificationTypes = this[Keys.ENABLED_NOTIFICATION_TYPES]
                ?: defaults.enabledNotificationTypes,
            weatherPollMinutes = this[Keys.WEATHER_POLL_MINUTES] ?: defaults.weatherPollMinutes,
            otaManifestUrl = this[Keys.OTA_MANIFEST_URL],
        )
    }

    suspend fun setTheme(theme: String) = context.dataStore.edit { it[Keys.THEME] = theme }

    suspend fun setAccentColor(hex: String) = context.dataStore.edit { it[Keys.ACCENT_COLOR] = hex }

    suspend fun setUnits(units: String) = context.dataStore.edit { it[Keys.UNITS] = units }

    suspend fun setClockFormat(format: String) = context.dataStore.edit { it[Keys.CLOCK_FORMAT] = format }

    suspend fun setLastDeviceAddress(address: String?) = context.dataStore.edit { prefs ->
        if (address == null) prefs.remove(Keys.LAST_DEVICE_ADDRESS) else prefs[Keys.LAST_DEVICE_ADDRESS] = address
    }

    suspend fun setNotificationTypeEnabled(type: String, enabled: Boolean) = context.dataStore.edit { prefs ->
        val current = prefs[Keys.ENABLED_NOTIFICATION_TYPES] ?: AppPreferences.DEFAULT_ENABLED_NOTIFICATION_TYPES
        prefs[Keys.ENABLED_NOTIFICATION_TYPES] = if (enabled) current + type else current - type
    }

    suspend fun setWeatherPollMinutes(minutes: Int) = context.dataStore.edit { it[Keys.WEATHER_POLL_MINUTES] = minutes }

    suspend fun setOtaManifestUrl(url: String) = context.dataStore.edit { it[Keys.OTA_MANIFEST_URL] = url }
}
