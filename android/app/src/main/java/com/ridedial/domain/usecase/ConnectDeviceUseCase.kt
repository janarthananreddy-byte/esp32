package com.ridedial.domain.usecase

import com.ridedial.data.repository.DeviceRepository
import javax.inject.Inject

/** Pairs and connects to a scanned device (Pairing screen "tap to pair"). */
class ConnectDeviceUseCase @Inject constructor(
    private val deviceRepository: DeviceRepository,
) {
    suspend operator fun invoke(address: String) = deviceRepository.connect(address)
}
