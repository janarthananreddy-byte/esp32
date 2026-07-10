package com.ridedial.domain.usecase

import com.ridedial.data.repository.DeviceRepository
import javax.inject.Inject

/** Pairing screen "hold to forget" — clears the bond and stops the background connection. */
class ForgetDeviceUseCase @Inject constructor(
    private val deviceRepository: DeviceRepository,
) {
    suspend operator fun invoke(address: String) = deviceRepository.forget(address)
}
