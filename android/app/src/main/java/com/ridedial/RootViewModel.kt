package com.ridedial

import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.ridedial.data.prefs.AppPreferences
import com.ridedial.data.prefs.SettingsDataStore
import com.ridedial.data.repository.DeviceRepository
import dagger.hilt.android.lifecycle.HiltViewModel
import javax.inject.Inject
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.launch

/**
 * App-root ViewModel: supplies the live accent color to [com.ridedial.ui.theme.RideDialTheme]
 * and kicks off the silent bonded-device reconnect (BLE_PROTOCOL.md §6) once on process start.
 */
@HiltViewModel
class RootViewModel @Inject constructor(
    settingsDataStore: SettingsDataStore,
    private val deviceRepository: DeviceRepository,
) : ViewModel() {

    val appPreferences: StateFlow<AppPreferences> = settingsDataStore.preferences
        .stateIn(viewModelScope, SharingStarted.Eagerly, AppPreferences())

    init {
        viewModelScope.launch {
            deviceRepository.reconnectToLastKnownDevice()
        }
    }
}
