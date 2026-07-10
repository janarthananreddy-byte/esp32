package com.ridedial.domain.model

import kotlinx.serialization.Serializable

/**
 * Mirrors BLE_PROTOCOL.md §3.1 — Device Info characteristic (Read only,
 * Device→Phone). All fields nullable: per §5 of the protocol, a missing
 * field means "unknown," never a coerced default.
 */
@Serializable
data class DeviceInfo(
    val model: String? = null,
    val firmware: String? = null,
    val hardware: String? = null,
    val serial: String? = null,
    val protocolVersion: Int? = null,
)
