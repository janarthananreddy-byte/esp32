package com.ridedial.domain.model

import kotlinx.serialization.Serializable

/**
 * Mirrors BLE_PROTOCOL.md §3.2 — Battery characteristic (Read + Notify,
 * Device→Phone). Firmware notifies on >=1% change or a charge-state flip,
 * min interval 5s.
 */
@Serializable
data class BatteryStatus(
    val level: Int? = null,
    val charging: Boolean? = null,
    val voltageMv: Int? = null,
    val lowBattery: Boolean? = null,
)
