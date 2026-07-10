package com.ridedial.ui.settings

import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.ridedial.data.prefs.AppPreferences
import com.ridedial.data.repository.DeviceRepository
import com.ridedial.data.repository.SettingsRepository
import com.ridedial.domain.model.DeviceInfo
import com.ridedial.domain.model.RideDialSettings
import com.ridedial.domain.usecase.PushWeatherToDeviceUseCase
import com.ridedial.ota.OtaManager
import com.ridedial.ota.OtaProgress
import dagger.hilt.android.lifecycle.HiltViewModel
import javax.inject.Inject
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.launch

@HiltViewModel
class SettingsViewModel @Inject constructor(
    private val settingsRepository: SettingsRepository,
    deviceRepository: DeviceRepository,
    private val otaManager: OtaManager,
    private val pushWeatherToDevice: PushWeatherToDeviceUseCase,
) : ViewModel() {

    val deviceSettings: StateFlow<RideDialSettings?> = settingsRepository.deviceSettings
    val deviceInfo: StateFlow<DeviceInfo?> = deviceRepository.deviceInfo
    val appPreferences: StateFlow<AppPreferences> = settingsRepository.appPreferences
        .stateIn(viewModelScope, SharingStarted.WhileSubscribed(5_000), AppPreferences())
    val otaProgress: StateFlow<OtaProgress> = otaManager.progress

    fun setUnits(units: String) = viewModelScope.launch { settingsRepository.setUnits(units) }
    fun setClockFormat(format: String) = viewModelScope.launch { settingsRepository.setClockFormat(format) }
    fun setTheme(theme: String) = viewModelScope.launch { settingsRepository.setTheme(theme) }
    fun setBrightness(percent: Int) = viewModelScope.launch { settingsRepository.setBrightness(percent) }
    fun setAutoSleepSec(seconds: Int) = viewModelScope.launch { settingsRepository.setAutoSleepSec(seconds) }
    fun setScreenTimeoutSec(seconds: Int) = viewModelScope.launch { settingsRepository.setScreenTimeoutSec(seconds) }
    fun setAccentColor(hex: String) = viewModelScope.launch { settingsRepository.setAccentColor(hex) }
    fun setNightMode(mode: String) = viewModelScope.launch { settingsRepository.setNightMode(mode) }
    fun setBluetoothEnabled(enabled: Boolean) = viewModelScope.launch { settingsRepository.setBluetoothEnabled(enabled) }

    fun setNotificationTypeEnabled(type: String, enabled: Boolean) =
        viewModelScope.launch { settingsRepository.setNotificationTypeEnabled(type, enabled) }

    fun resetDeviceToDefaults() = viewModelScope.launch { settingsRepository.resetDeviceToDefaults() }

    fun refreshWeatherNow() = viewModelScope.launch { pushWeatherToDevice() }

    fun setOtaManifestUrl(url: String) = viewModelScope.launch { settingsRepository.setOtaManifestUrl(url) }

    fun startOtaUpdate(firmwareUrl: String, version: String) = viewModelScope.launch { otaManager.performUpdate(firmwareUrl, version) }

    fun commitOta() = viewModelScope.launch { otaManager.commit() }

    fun abortOta() = viewModelScope.launch { otaManager.abort() }
}
