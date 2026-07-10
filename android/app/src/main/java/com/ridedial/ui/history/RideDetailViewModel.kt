package com.ridedial.ui.history

import androidx.lifecycle.SavedStateHandle
import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.ridedial.data.local.RideWithPoints
import com.ridedial.data.repository.RideHistoryRepository
import com.ridedial.ui.navigation.RIDE_ID_ARG
import dagger.hilt.android.lifecycle.HiltViewModel
import javax.inject.Inject
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch

@HiltViewModel
class RideDetailViewModel @Inject constructor(
    savedStateHandle: SavedStateHandle,
    private val rideHistoryRepository: RideHistoryRepository,
) : ViewModel() {

    private val rideId: Long = checkNotNull(savedStateHandle[RIDE_ID_ARG])

    private val _ride = MutableStateFlow<RideWithPoints?>(null)
    val ride: StateFlow<RideWithPoints?> = _ride.asStateFlow()

    init {
        viewModelScope.launch {
            _ride.value = rideHistoryRepository.getRideDetail(rideId)
        }
    }
}
