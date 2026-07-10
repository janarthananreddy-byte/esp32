package com.ridedial.data.repository

import com.ridedial.ble.BleConnectionManager
import com.ridedial.data.prefs.AppPreferences
import com.ridedial.data.prefs.SettingsDataStore
import com.ridedial.domain.model.RideDialSettings
import javax.inject.Inject
import javax.inject.Singleton
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.StateFlow

/**
 * Merges the two settings surfaces:
 * - [deviceSettings]: BLE_PROTOCOL.md §3.6, device is source of truth, synced live.
 * - [appPreferences]: phone-only prefs (DataStore) — last device, notification
 *   toggles, weather cadence, OTA manifest URL.
 */
@Singleton
class SettingsRepository @Inject constructor(
    private val bleConnectionManager: BleConnectionManager,
    private val settingsDataStore: SettingsDataStore,
) {
    val deviceSettings: StateFlow<RideDialSettings?> = bleConnectionManager.settings
    val appPreferences: Flow<AppPreferences> = settingsDataStore.preferences

    /** Writes a partial (or full) update; firmware merges by key and notifies the result back. */
    suspend fun updateDeviceSettings(partial: RideDialSettings): Boolean =
        bleConnectionManager.writeSettings(partial)

    suspend fun setAccentColor(hex: String) {
        settingsDataStore.setAccentColor(hex)
        bleConnectionManager.writeSettings(RideDialSettings(accentColor = hex))
    }

    suspend fun setUnits(units: String) {
        settingsDataStore.setUnits(units)
        bleConnectionManager.writeSettings(RideDialSettings(units = units))
    }

    suspend fun setClockFormat(format: String) {
        settingsDataStore.setClockFormat(format)
        bleConnectionManager.writeSettings(RideDialSettings(clockFormat = format))
    }

    suspend fun setTheme(theme: String) {
        settingsDataStore.setTheme(theme)
        bleConnectionManager.writeSettings(RideDialSettings(theme = theme))
    }

    suspend fun setBrightness(percent: Int) {
        bleConnectionManager.writeSettings(RideDialSettings(brightness = percent.coerceIn(0, 100)))
    }

    suspend fun setAutoSleepSec(seconds: Int) {
        bleConnectionManager.writeSettings(RideDialSettings(autoSleepSec = seconds))
    }

    suspend fun setScreenTimeoutSec(seconds: Int) {
        bleConnectionManager.writeSettings(RideDialSettings(screenTimeoutSec = seconds))
    }

    suspend fun setNightMode(mode: String) {
        bleConnectionManager.writeSettings(RideDialSettings(nightMode = mode))
    }

    suspend fun setBluetoothEnabled(enabled: Boolean) {
        bleConnectionManager.writeSettings(RideDialSettings(bluetoothEnabled = enabled))
    }

    suspend fun setNotificationTypeEnabled(type: String, enabled: Boolean) =
        settingsDataStore.setNotificationTypeEnabled(type, enabled)

    suspend fun setWeatherPollMinutes(minutes: Int) = settingsDataStore.setWeatherPollMinutes(minutes)

    suspend fun setOtaManifestUrl(url: String) = settingsDataStore.setOtaManifestUrl(url)

    /**
     * "Reset device" per the Settings screen spec. BLE_PROTOCOL.md does not
     * define a dedicated factory-reset opcode (no `action:"reset"` on any
     * characteristic as of v1.0) — the closest documented mechanism is
     * writing the Settings characteristic back to firmware defaults, which
     * `settings/SettingsManager` persists like any other write. This is
     * therefore a "reset settings to factory defaults" write, not a true
     * device wipe/reboot. See android/README.md for the full note; if
     * firmware later adds a real reset opcode, wire it in here.
     */
    suspend fun resetDeviceToDefaults(): Boolean = bleConnectionManager.writeSettings(
        RideDialSettings(
            theme = "dark",
            brightness = 80,
            units = "metric",
            clockFormat = "24h",
            autoSleepSec = 30,
            screenTimeoutSec = 60,
            accentColor = "#4cc38a",
            nightMode = "auto",
            bluetoothEnabled = true,
        ),
    )
}
