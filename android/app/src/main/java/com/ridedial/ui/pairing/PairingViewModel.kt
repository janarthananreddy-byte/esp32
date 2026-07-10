package com.ridedial.ui.pairing

import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.ridedial.ble.ConnectionState
import com.ridedial.ble.RideDialScanResult
import com.ridedial.data.repository.DeviceRepository
import com.ridedial.domain.usecase.ConnectDeviceUseCase
import com.ridedial.domain.usecase.ForgetDeviceUseCase
import dagger.hilt.android.lifecycle.HiltViewModel
import javax.inject.Inject
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.launch

@HiltViewModel
class PairingViewModel @Inject constructor(
    private val deviceRepository: DeviceRepository,
    private val connectDevice: ConnectDeviceUseCase,
    private val forgetDevice: ForgetDeviceUseCase,
) : ViewModel() {

    val connectionState: StateFlow<ConnectionState> = deviceRepository.connectionState
    val scanResults: StateFlow<List<RideDialScanResult>> = deviceRepository.scanResults

    fun startScan() = deviceRepository.startScan()
    fun stopScan() = deviceRepository.stopScan()

    fun connect(address: String) {
        viewModelScope.launch { connectDevice(address) }
    }

    fun forget(address: String) {
        viewModelScope.launch { forgetDevice(address) }
    }

    override fun onCleared() {
        deviceRepository.stopScan()
        super.onCleared()
    }
}
