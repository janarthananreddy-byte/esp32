package com.ridedial.ui.dashboard

import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.ridedial.ble.BleConnectionManager
import com.ridedial.ble.ConnectionState
import com.ridedial.data.location.LocationSample
import com.ridedial.domain.model.BatteryStatus
import com.ridedial.domain.model.DeviceInfo
import com.ridedial.domain.model.MusicNowPlaying
import com.ridedial.domain.model.RideSnapshot
import com.ridedial.domain.model.RideState
import com.ridedial.domain.usecase.StartRideUseCase
import com.ridedial.domain.usecase.StopRideUseCase
import dagger.hilt.android.lifecycle.HiltViewModel
import javax.inject.Inject
import kotlinx.coroutines.Job
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.stateIn
import kotlinx.coroutines.launch

@HiltViewModel
class DashboardViewModel @Inject constructor(
    private val bleConnectionManager: BleConnectionManager,
    private val startRideUseCase: StartRideUseCase,
    private val stopRideUseCase: StopRideUseCase,
) : ViewModel() {

    val connectionState: StateFlow<ConnectionState> = bleConnectionManager.connectionState
    val rideData: StateFlow<RideSnapshot?> = bleConnectionManager.rideData
    val battery: StateFlow<BatteryStatus?> = bleConnectionManager.battery
    val musicNowPlaying: StateFlow<MusicNowPlaying?> = bleConnectionManager.musicNowPlaying
    val deviceInfo: StateFlow<DeviceInfo?> = bleConnectionManager.deviceInfo

    private val recordedRoute = mutableListOf<LocationSample>()
    private var recordingJob: Job? = null
    private var wasRiding = false

    init {
        viewModelScope.launch {
            bleConnectionManager.rideData.collect { snapshot ->
                val isRiding = snapshot?.rideState == RideState.RIDING
                if (isRiding && !wasRiding) {
                    beginRouteRecording()
                } else if (!isRiding && wasRiding) {
                    finishRouteRecording(snapshot)
                }
                wasRiding = isRiding
            }
        }
    }

    private fun beginRouteRecording() {
        recordedRoute.clear()
        recordingJob?.cancel()
        recordingJob = viewModelScope.launch {
            startRideUseCase().collect { sample -> recordedRoute.add(sample) }
        }
    }

    private fun finishRouteRecording(finalSnapshot: RideSnapshot?) {
        recordingJob?.cancel()
        recordingJob = null
        if (finalSnapshot != null) {
            val route = recordedRoute.toList()
            viewModelScope.launch { stopRideUseCase(finalSnapshot, route) }
        }
        recordedRoute.clear()
    }

    override fun onCleared() {
        recordingJob?.cancel()
        super.onCleared()
    }
}
