package com.ridedial.data.repository

import android.content.Context
import com.ridedial.ble.BleConnectionManager
import com.ridedial.ble.ConnectionState
import com.ridedial.ble.RideDialBleService
import com.ridedial.ble.RideDialScanResult
import com.ridedial.data.prefs.SettingsDataStore
import com.ridedial.domain.model.BatteryStatus
import com.ridedial.domain.model.DeviceInfo
import dagger.hilt.android.qualifiers.ApplicationContext
import javax.inject.Inject
import javax.inject.Singleton
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.flow.map

/**
 * App-facing façade over [BleConnectionManager]: adds "remember + auto
 * reconnect to the last bonded device" (BLE_PROTOCOL.md §6) and starts/stops
 * the persistent connection [RideDialBleService].
 */
@Singleton
class DeviceRepository @Inject constructor(
    private val bleConnectionManager: BleConnectionManager,
    private val settingsDataStore: SettingsDataStore,
    @ApplicationContext private val context: Context,
) {
    val connectionState: StateFlow<ConnectionState> = bleConnectionManager.connectionState
    val scanResults: StateFlow<List<RideDialScanResult>> = bleConnectionManager.scanResults
    val rssi: StateFlow<Int?> = bleConnectionManager.rssi
    val deviceInfo: StateFlow<DeviceInfo?> = bleConnectionManager.deviceInfo
    val battery: StateFlow<BatteryStatus?> = bleConnectionManager.battery
    val lastDeviceAddress: Flow<String?> = settingsDataStore.preferences.map { it.lastDeviceAddress }

    fun startScan() = bleConnectionManager.startScan()
    fun stopScan() = bleConnectionManager.stopScan()

    /** User-initiated pairing connect from the Pairing screen. */
    suspend fun connect(address: String) {
        settingsDataStore.setLastDeviceAddress(address)
        bleConnectionManager.connect(address, autoConnect = false)
        RideDialBleService.start(context)
    }

    /** Silent reconnect to the last bonded device, e.g. on app/process start. */
    suspend fun reconnectToLastKnownDevice(): Boolean {
        val address = settingsDataStore.preferences.first().lastDeviceAddress ?: return false
        bleConnectionManager.connect(address, autoConnect = true)
        RideDialBleService.start(context)
        return true
    }

    fun disconnect() = bleConnectionManager.disconnect()

    /** Clears the bond on both sides (firmware side is out of this app's control; see §7). */
    suspend fun forget(address: String) {
        bleConnectionManager.forget(address)
        settingsDataStore.setLastDeviceAddress(null)
        RideDialBleService.stop(context)
    }
}
