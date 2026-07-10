package com.ridedial.ble

/**
 * Connection state machine exposed to the rest of the app as a
 * `StateFlow<ConnectionState>` — no raw `BluetoothGattCallback` soup leaks
 * past [BleConnectionManager]. Mirrors the sequence in
 * docs/diagrams.md "BLE Connection Sequence".
 */
sealed interface ConnectionState {
    data object Idle : ConnectionState
    data object Scanning : ConnectionState
    data class Connecting(val address: String, val name: String?) : ConnectionState
    data class DiscoveringServices(val address: String, val name: String?) : ConnectionState
    data class Bonding(val address: String, val name: String?) : ConnectionState
    data class Connected(
        val address: String,
        val name: String?,
        val mtu: Int,
        val bonded: Boolean,
    ) : ConnectionState
    data class Disconnected(
        val address: String?,
        val name: String?,
        val willAutoReconnect: Boolean,
    ) : ConnectionState
    data class Failed(val address: String?, val reason: String) : ConnectionState
}

/** A single BLE advertisement matching [RideDialGattProfile.SERVICE], surfaced to the Pairing screen. */
data class RideDialScanResult(
    val address: String,
    val name: String?,
    val rssi: Int,
    val bonded: Boolean,
)
