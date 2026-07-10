package com.ridedial.ui.history

import androidx.lifecycle.ViewModel
import androidx.lifecycle.viewModelScope
import com.ridedial.data.local.RideEntity
import com.ridedial.data.repository.RideHistoryRepository
import dagger.hilt.android.lifecycle.HiltViewModel
import javax.inject.Inject
import kotlinx.coroutines.flow.SharingStarted
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.stateIn

@HiltViewModel
class RideHistoryViewModel @Inject constructor(
    rideHistoryRepository: RideHistoryRepository,
) : ViewModel() {
    val rides: StateFlow<List<RideEntity>> = rideHistoryRepository.observeRides()
        .stateIn(viewModelScope, SharingStarted.WhileSubscribed(5_000), emptyList())
}
