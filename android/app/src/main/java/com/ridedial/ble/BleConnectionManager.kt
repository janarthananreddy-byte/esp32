package com.ridedial.ble

import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothGatt
import android.bluetooth.BluetoothGattCallback
import android.bluetooth.BluetoothGattCharacteristic
import android.bluetooth.BluetoothGattDescriptor
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothProfile
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanFilter
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.os.Build
import android.os.ParcelUuid
import android.util.Log
import androidx.core.content.ContextCompat
import com.ridedial.ble.codec.BatteryCodec
import com.ridedial.ble.codec.DeviceInfoCodec
import com.ridedial.ble.codec.MusicControlCodec
import com.ridedial.ble.codec.NavigationCodec
import com.ridedial.ble.codec.NotificationCodec
import com.ridedial.ble.codec.OtaControlCodec
import com.ridedial.ble.codec.RideDataCodec
import com.ridedial.ble.codec.SettingsCodec
import com.ridedial.ble.codec.WeatherCodec
import com.ridedial.domain.model.BatteryStatus
import com.ridedial.domain.model.DeviceInfo
import com.ridedial.domain.model.MusicCommand
import com.ridedial.domain.model.MusicMessage
import com.ridedial.domain.model.MusicNowPlaying
import com.ridedial.domain.model.NavState
import com.ridedial.domain.model.OtaBeginRequest
import com.ridedial.domain.model.OtaControlEvent
import com.ridedial.domain.model.OtaSimpleAction
import com.ridedial.domain.model.PhoneNotification
import com.ridedial.domain.model.RideDialSettings
import com.ridedial.domain.model.RideSnapshot
import com.ridedial.domain.model.WeatherPayload
import dagger.hilt.android.qualifiers.ApplicationContext
import java.util.UUID
import javax.inject.Inject
import javax.inject.Singleton
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableSharedFlow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.SharedFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asSharedFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlinx.coroutines.suspendCancellableCoroutine
import kotlin.coroutines.resume

/**
 * Native `BluetoothGatt`/`BluetoothLeScanner` GATT client for the RideDial
 * peripheral. Owns the entire connection lifecycle (scan → connect → MTU →
 * bond → discover → subscribe) as a state machine published via
 * [connectionState], and all characteristic reads/notifies as per-type
 * `StateFlow`s. No `BluetoothGattCallback` is ever exposed outside this
 * class.
 *
 * Every GATT operation on a given [BluetoothGatt] must complete before the
 * next one starts (the Android BLE stack silently drops overlapping
 * requests), so all suspend operations here are serialized through
 * [gattMutex].
 */
@Singleton
class BleConnectionManager @Inject constructor(
    @ApplicationContext private val context: Context,
) {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private val gattMutex = Mutex()

    private val bluetoothManager: BluetoothManager? =
        context.getSystemService(Context.BLUETOOTH_SERVICE) as? BluetoothManager
    private val adapter: BluetoothAdapter? get() = bluetoothManager?.adapter

    private var gatt: BluetoothGatt? = null
    private var isAutoConnectGatt: Boolean = false
    private var rssiPollingJob: Job? = null
    private var bondReceiver: BroadcastReceiver? = null

    // --- Public state -------------------------------------------------

    private val _connectionState = MutableStateFlow<ConnectionState>(ConnectionState.Idle)
    val connectionState: StateFlow<ConnectionState> = _connectionState.asStateFlow()

    private val _scanResults = MutableStateFlow<List<RideDialScanResult>>(emptyList())
    val scanResults: StateFlow<List<RideDialScanResult>> = _scanResults.asStateFlow()

    private val _rssi = MutableStateFlow<Int?>(null)
    val rssi: StateFlow<Int?> = _rssi.asStateFlow()

    private val _deviceInfo = MutableStateFlow<DeviceInfo?>(null)
    val deviceInfo: StateFlow<DeviceInfo?> = _deviceInfo.asStateFlow()

    private val _battery = MutableStateFlow<BatteryStatus?>(null)
    val battery: StateFlow<BatteryStatus?> = _battery.asStateFlow()

    private val _rideData = MutableStateFlow<RideSnapshot?>(null)
    val rideData: StateFlow<RideSnapshot?> = _rideData.asStateFlow()

    private val _musicNowPlaying = MutableStateFlow<MusicNowPlaying?>(null)
    val musicNowPlaying: StateFlow<MusicNowPlaying?> = _musicNowPlaying.asStateFlow()

    private val _musicCommands = MutableSharedFlow<MusicCommand>(extraBufferCapacity = 8)
    val musicCommands: SharedFlow<MusicCommand> = _musicCommands.asSharedFlow()

    private val _settings = MutableStateFlow<RideDialSettings?>(null)
    val settings: StateFlow<RideDialSettings?> = _settings.asStateFlow()

    private val _otaEvents = MutableSharedFlow<OtaControlEvent>(extraBufferCapacity = 16)
    val otaEvents: SharedFlow<OtaControlEvent> = _otaEvents.asSharedFlow()

    // --- Pending continuations (one at a time, guarded by gattMutex) --
    // (Bonding uses its own locally-scoped continuation inside ensureBonded()
    // rather than a field here, since it's resolved by a BroadcastReceiver,
    // not a BluetoothGattCallback method.)

    private var pendingServiceDiscovery: kotlin.coroutines.Continuation<Boolean>? = null
    private var pendingMtu: kotlin.coroutines.Continuation<Int?>? = null
    private var pendingRead: kotlin.coroutines.Continuation<ByteArray?>? = null
    private var pendingWrite: kotlin.coroutines.Continuation<Boolean>? = null
    private var pendingDescriptorWrite: kotlin.coroutines.Continuation<Boolean>? = null
    private var pendingRssi: kotlin.coroutines.Continuation<Int?>? = null

    // --- Permission helpers --------------------------------------------

    private fun hasConnectPermission(): Boolean =
        Build.VERSION.SDK_INT < Build.VERSION_CODES.S ||
            ContextCompat.checkSelfPermission(context, android.Manifest.permission.BLUETOOTH_CONNECT) ==
            android.content.pm.PackageManager.PERMISSION_GRANTED

    private fun hasScanPermission(): Boolean =
        Build.VERSION.SDK_INT < Build.VERSION_CODES.S ||
            ContextCompat.checkSelfPermission(context, android.Manifest.permission.BLUETOOTH_SCAN) ==
            android.content.pm.PackageManager.PERMISSION_GRANTED

    // --- Scanning --------------------------------------------------------

    private val scanner get() = adapter?.bluetoothLeScanner

    private val scanCallback = object : ScanCallback() {
        override fun onScanResult(callbackType: Int, result: ScanResult) {
            addScanResult(result)
        }

        override fun onBatchScanResults(results: MutableList<ScanResult>) {
            results.forEach { addScanResult(it) }
        }

        override fun onScanFailed(errorCode: Int) {
            Log.w(TAG, "BLE scan failed, code=$errorCode")
            _connectionState.value = ConnectionState.Failed(null, "scan_failed_$errorCode")
        }
    }

    @SuppressLint("MissingPermission")
    private fun addScanResult(result: ScanResult) {
        val device = result.device
        val name = result.scanRecord?.deviceName ?: device.name
        val bonded = device.bondState == BluetoothDevice.BOND_BONDED
        val entry = RideDialScanResult(device.address, name, result.rssi, bonded)
        _scanResults.value = (_scanResults.value.filterNot { it.address == entry.address } + entry)
            .sortedByDescending { it.rssi }
    }

    /** Starts scanning, filtered by [RideDialGattProfile.SERVICE] per BLE_PROTOCOL.md §1. */
    @SuppressLint("MissingPermission")
    fun startScan() {
        if (!hasScanPermission()) {
            _connectionState.value = ConnectionState.Failed(null, "missing_scan_permission")
            return
        }
        val leScanner = scanner ?: run {
            _connectionState.value = ConnectionState.Failed(null, "bluetooth_unavailable")
            return
        }
        _scanResults.value = emptyList()
        val filter = ScanFilter.Builder()
            .setServiceUuid(ParcelUuid(RideDialGattProfile.SERVICE))
            .build()
        val settings = ScanSettings.Builder()
            .setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY)
            .build()
        _connectionState.value = ConnectionState.Scanning
        leScanner.startScan(listOf(filter), settings, scanCallback)
    }

    @SuppressLint("MissingPermission")
    fun stopScan() {
        if (!hasScanPermission()) return
        scanner?.stopScan(scanCallback)
        if (_connectionState.value is ConnectionState.Scanning) {
            _connectionState.value = ConnectionState.Idle
        }
    }

    // --- Connect / bond / discover / subscribe pipeline ------------------

    /**
     * Connects to [address]. Pass `autoConnect = true` to reconnect to an
     * already-bonded device silently in the background (BLE_PROTOCOL.md
     * §6); use `autoConnect = false` for the first, user-initiated pairing
     * connection (faster initial connect).
     */
    @SuppressLint("MissingPermission")
    fun connect(address: String, autoConnect: Boolean) {
        if (!hasConnectPermission()) {
            _connectionState.value = ConnectionState.Failed(address, "missing_connect_permission")
            return
        }
        val bluetoothAdapter = adapter ?: run {
            _connectionState.value = ConnectionState.Failed(address, "bluetooth_unavailable")
            return
        }
        stopScan()
        val device = bluetoothAdapter.getRemoteDevice(address)
        isAutoConnectGatt = autoConnect
        _connectionState.value = ConnectionState.Connecting(address, device.name)
        gatt = device.connectGatt(context, autoConnect, gattCallback, BluetoothDevice.TRANSPORT_LE)
    }

    @SuppressLint("MissingPermission")
    fun disconnect() {
        rssiPollingJob?.cancel()
        gatt?.disconnect()
    }

    /** Clears the bond on the phone side per BLE_PROTOCOL.md §7 ("Forget"). */
    @SuppressLint("MissingPermission")
    fun forget(address: String) {
        val device = adapter?.getRemoteDevice(address) ?: return
        rssiPollingJob?.cancel()
        gatt?.disconnect()
        gatt?.close()
        gatt = null
        try {
            // BluetoothDevice.removeBond() is a hidden/system API; reflection is the
            // standard, widely-used workaround (no public API exists as of API 34).
            val method = device.javaClass.getMethod("removeBond")
            method.invoke(device)
        } catch (e: Exception) {
            Log.w(TAG, "removeBond() reflection failed for $address", e)
        }
        _connectionState.value = ConnectionState.Disconnected(address, device.name, willAutoReconnect = false)
    }

    private val gattCallback = object : BluetoothGattCallback() {
        @SuppressLint("MissingPermission")
        override fun onConnectionStateChange(g: BluetoothGatt, status: Int, newState: Int) {
            when (newState) {
                BluetoothProfile.STATE_CONNECTED -> {
                    scope.launch { runConnectPipeline(g) }
                }
                BluetoothProfile.STATE_DISCONNECTED -> {
                    rssiPollingJob?.cancel()
                    val addr = g.device?.address
                    val name = g.device?.name
                    _connectionState.value = ConnectionState.Disconnected(addr, name, willAutoReconnect = isAutoConnectGatt)
                    if (!isAutoConnectGatt) {
                        // Non-autoConnect GATTs must be closed; future silent reconnects
                        // go through connect(address, autoConnect = true) once bonded.
                        g.close()
                        gatt = null
                    }
                }
            }
        }

        override fun onServicesDiscovered(g: BluetoothGatt, status: Int) {
            pendingServiceDiscovery?.let { it.resume(status == BluetoothGatt.GATT_SUCCESS); pendingServiceDiscovery = null }
        }

        override fun onMtuChanged(g: BluetoothGatt, mtu: Int, status: Int) {
            pendingMtu?.let { it.resume(if (status == BluetoothGatt.GATT_SUCCESS) mtu else null); pendingMtu = null }
        }

        @Suppress("DEPRECATION")
        override fun onCharacteristicRead(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic, status: Int) {
            val value = if (status == BluetoothGatt.GATT_SUCCESS) characteristic.value else null
            pendingRead?.let { it.resume(value); pendingRead = null }
            handleIncoming(characteristic.uuid, value)
        }

        override fun onCharacteristicRead(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic, value: ByteArray, status: Int) {
            val result = if (status == BluetoothGatt.GATT_SUCCESS) value else null
            pendingRead?.let { it.resume(result); pendingRead = null }
            handleIncoming(characteristic.uuid, result)
        }

        override fun onCharacteristicWrite(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic, status: Int) {
            pendingWrite?.let { it.resume(status == BluetoothGatt.GATT_SUCCESS); pendingWrite = null }
        }

        override fun onDescriptorWrite(g: BluetoothGatt, descriptor: BluetoothGattDescriptor, status: Int) {
            pendingDescriptorWrite?.let { it.resume(status == BluetoothGatt.GATT_SUCCESS); pendingDescriptorWrite = null }
        }

        @Suppress("DEPRECATION")
        override fun onCharacteristicChanged(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic) {
            handleIncoming(characteristic.uuid, characteristic.value)
        }

        override fun onCharacteristicChanged(g: BluetoothGatt, characteristic: BluetoothGattCharacteristic, value: ByteArray) {
            handleIncoming(characteristic.uuid, value)
        }

        override fun onReadRemoteRssi(g: BluetoothGatt, rssiValue: Int, status: Int) {
            val result = if (status == BluetoothGatt.GATT_SUCCESS) rssiValue else null
            pendingRssi?.let { it.resume(result); pendingRssi = null }
            if (result != null) _rssi.value = result
        }
    }

    private fun handleIncoming(uuid: UUID, value: ByteArray?) {
        when (uuid) {
            RideDialGattProfile.CHAR_DEVICE_INFO -> DeviceInfoCodec.decode(value)?.let { _deviceInfo.value = it }
            RideDialGattProfile.CHAR_BATTERY -> BatteryCodec.decode(value)?.let { _battery.value = it }
            RideDialGattProfile.CHAR_RIDE_DATA -> RideDataCodec.decode(value)?.let { _rideData.value = it }
            RideDialGattProfile.CHAR_MUSIC_CONTROL -> when (val msg = MusicControlCodec.decode(value)) {
                is MusicMessage.NowPlaying -> _musicNowPlaying.value = msg.payload
                is MusicMessage.Command -> _musicCommands.tryEmit(msg.payload)
                is MusicMessage.Unknown, null -> Unit
            }
            RideDialGattProfile.CHAR_SETTINGS -> SettingsCodec.decode(value)?.let { _settings.value = it }
            RideDialGattProfile.CHAR_OTA_CONTROL -> OtaControlCodec.decodeEvent(value)?.let { _otaEvents.tryEmit(it) }
        }
    }

    @SuppressLint("MissingPermission")
    private suspend fun runConnectPipeline(g: BluetoothGatt) {
        val address = g.device.address
        val name = g.device.name
        _connectionState.value = ConnectionState.DiscoveringServices(address, name)

        val discovered = gattMutex.withLock { discoverServicesSuspend(g) }
        if (!discovered) {
            _connectionState.value = ConnectionState.Failed(address, "service_discovery_failed")
            return
        }

        val mtu = gattMutex.withLock { requestMtuSuspend(g, RideDialGattProfile.REQUESTED_MTU) }

        if (g.device.bondState != BluetoothDevice.BOND_BONDED) {
            _connectionState.value = ConnectionState.Bonding(address, name)
            val bonded = ensureBonded(g.device)
            if (!bonded) {
                _connectionState.value = ConnectionState.Failed(address, "bonding_failed")
                return
            }
        }

        // Read initial snapshots, then subscribe to everything that notifies.
        gattMutex.withLock {
            readCharacteristicSuspend(g, RideDialGattProfile.CHAR_DEVICE_INFO)?.let {
                DeviceInfoCodec.decode(it)?.let { info -> _deviceInfo.value = info }
            }
            readCharacteristicSuspend(g, RideDialGattProfile.CHAR_BATTERY)?.let {
                BatteryCodec.decode(it)?.let { battery -> _battery.value = battery }
            }
        }
        RideDialGattProfile.NOTIFY_CHARACTERISTICS.forEach { uuid ->
            gattMutex.withLock { enableNotifySuspend(g, uuid) }
        }

        _connectionState.value = ConnectionState.Connected(
            address = address,
            name = name,
            mtu = mtu ?: RideDialGattProfile.REQUESTED_MTU,
            bonded = true,
        )
        startRssiPolling(g)
    }

    private fun startRssiPolling(g: BluetoothGatt) {
        rssiPollingJob?.cancel()
        rssiPollingJob = scope.launch {
            while (true) {
                delay(RSSI_POLL_INTERVAL_MS)
                gattMutex.withLock { readRssiSuspend(g) }
            }
        }
    }

    // --- Bonding ----------------------------------------------------------

    @Suppress("DEPRECATION")
    @SuppressLint("MissingPermission")
    private suspend fun ensureBonded(device: BluetoothDevice): Boolean {
        if (device.bondState == BluetoothDevice.BOND_BONDED) return true
        return suspendCancellableCoroutine { cont ->
            val filter = IntentFilter(BluetoothDevice.ACTION_BOND_STATE_CHANGED)
            val receiver = object : BroadcastReceiver() {
                override fun onReceive(ctx: Context, intent: Intent) {
                    val extraDevice: BluetoothDevice? = intent.getParcelableExtra(BluetoothDevice.EXTRA_DEVICE)
                    if (extraDevice?.address != device.address) return
                    when (intent.getIntExtra(BluetoothDevice.EXTRA_BOND_STATE, BluetoothDevice.ERROR)) {
                        BluetoothDevice.BOND_BONDED -> {
                            context.unregisterReceiver(this)
                            bondReceiver = null
                            if (cont.isActive) cont.resume(true)
                        }
                        BluetoothDevice.BOND_NONE -> {
                            context.unregisterReceiver(this)
                            bondReceiver = null
                            if (cont.isActive) cont.resume(false)
                        }
                    }
                }
            }
            bondReceiver = receiver
            ContextCompat.registerReceiver(context, receiver, filter, ContextCompat.RECEIVER_EXPORTED)
            cont.invokeOnCancellation {
                try { context.unregisterReceiver(receiver) } catch (e: IllegalArgumentException) { /* not registered */ }
            }
            if (!device.createBond()) {
                context.unregisterReceiver(receiver)
                bondReceiver = null
                cont.resume(false)
            }
        }
    }

    // --- Low-level suspend GATT primitives (call only while holding gattMutex) --

    @SuppressLint("MissingPermission")
    private suspend fun discoverServicesSuspend(g: BluetoothGatt): Boolean = suspendCancellableCoroutine { cont ->
        pendingServiceDiscovery = cont
        if (!g.discoverServices()) {
            pendingServiceDiscovery = null
            cont.resume(false)
        }
    }

    @SuppressLint("MissingPermission")
    private suspend fun requestMtuSuspend(g: BluetoothGatt, mtu: Int): Int? = suspendCancellableCoroutine { cont ->
        pendingMtu = cont
        if (!g.requestMtu(mtu)) {
            pendingMtu = null
            cont.resume(null)
        }
    }

    @SuppressLint("MissingPermission")
    private suspend fun readCharacteristicSuspend(g: BluetoothGatt, uuid: UUID): ByteArray? {
        val characteristic = g.getService(RideDialGattProfile.SERVICE)?.getCharacteristic(uuid) ?: return null
        return suspendCancellableCoroutine { cont ->
            pendingRead = cont
            if (!g.readCharacteristic(characteristic)) {
                pendingRead = null
                cont.resume(null)
            }
        }
    }

    @Suppress("DEPRECATION")
    @SuppressLint("MissingPermission")
    private suspend fun writeCharacteristicSuspend(g: BluetoothGatt, uuid: UUID, value: ByteArray, writeType: Int): Boolean {
        val characteristic = g.getService(RideDialGattProfile.SERVICE)?.getCharacteristic(uuid) ?: return false
        return suspendCancellableCoroutine { cont ->
            pendingWrite = cont
            val submitted = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                g.writeCharacteristic(characteristic, value, writeType) == BluetoothGatt.GATT_SUCCESS
            } else {
                characteristic.writeType = writeType
                characteristic.value = value
                g.writeCharacteristic(characteristic)
            }
            if (!submitted) {
                pendingWrite = null
                cont.resume(false)
            }
        }
    }

    @Suppress("DEPRECATION")
    @SuppressLint("MissingPermission")
    private suspend fun enableNotifySuspend(g: BluetoothGatt, uuid: UUID): Boolean {
        val characteristic = g.getService(RideDialGattProfile.SERVICE)?.getCharacteristic(uuid) ?: return false
        if (!g.setCharacteristicNotification(characteristic, true)) return false
        val descriptor = characteristic.getDescriptor(RideDialGattProfile.CLIENT_CHARACTERISTIC_CONFIG) ?: return false
        return suspendCancellableCoroutine { cont ->
            pendingDescriptorWrite = cont
            val enableValue = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
            val submitted = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                g.writeDescriptor(descriptor, enableValue) == BluetoothGatt.GATT_SUCCESS
            } else {
                descriptor.value = enableValue
                g.writeDescriptor(descriptor)
            }
            if (!submitted) {
                pendingDescriptorWrite = null
                cont.resume(false)
            }
        }
    }

    @SuppressLint("MissingPermission")
    private suspend fun readRssiSuspend(g: BluetoothGatt): Int? = suspendCancellableCoroutine { cont ->
        pendingRssi = cont
        if (!g.readRemoteRssi()) {
            pendingRssi = null
            cont.resume(null)
        }
    }

    // --- Public write API (one per Phone→Device characteristic) -----------

    suspend fun writeWeather(payload: WeatherPayload): Boolean = withConnectedGatt { g ->
        writeCharacteristicSuspend(g, RideDialGattProfile.CHAR_WEATHER, WeatherCodec.encode(payload), BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)
    }

    suspend fun writeNavigation(nav: NavState): Boolean = withConnectedGatt { g ->
        writeCharacteristicSuspend(g, RideDialGattProfile.CHAR_NAVIGATION, NavigationCodec.encode(nav), BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)
    }

    suspend fun writeNotification(notification: PhoneNotification): Boolean = withConnectedGatt { g ->
        writeCharacteristicSuspend(g, RideDialGattProfile.CHAR_NOTIFICATIONS, NotificationCodec.encode(notification), BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)
    }

    suspend fun writeSettings(settings: RideDialSettings): Boolean {
        if (settings.isEmpty()) return true
        return withConnectedGatt { g ->
            writeCharacteristicSuspend(g, RideDialGattProfile.CHAR_SETTINGS, SettingsCodec.encode(settings), BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)
        }
    }

    suspend fun writeMusicNowPlaying(state: MusicNowPlaying): Boolean = withConnectedGatt { g ->
        writeCharacteristicSuspend(g, RideDialGattProfile.CHAR_MUSIC_CONTROL, MusicControlCodec.encodeNowPlaying(state), BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)
    }

    suspend fun writeOtaBegin(request: OtaBeginRequest): Boolean = withConnectedGatt { g ->
        writeCharacteristicSuspend(g, RideDialGattProfile.CHAR_OTA_CONTROL, OtaControlCodec.encodeBegin(request), BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)
    }

    suspend fun writeOtaAction(action: OtaSimpleAction): Boolean = withConnectedGatt { g ->
        writeCharacteristicSuspend(g, RideDialGattProfile.CHAR_OTA_CONTROL, OtaControlCodec.encodeAction(action), BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)
    }

    /** OTA Data is "Write (no response)" per BLE_PROTOCOL.md §2 — chunked MTU-3 raw binary. */
    suspend fun writeOtaDataChunk(chunk: ByteArray): Boolean = withConnectedGatt { g ->
        writeCharacteristicSuspend(g, RideDialGattProfile.CHAR_OTA_DATA, chunk, BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE)
    }

    private suspend fun withConnectedGatt(block: suspend (BluetoothGatt) -> Boolean): Boolean {
        val g = gatt ?: return false
        if (_connectionState.value !is ConnectionState.Connected) return false
        return gattMutex.withLock { block(g) }
    }

    companion object {
        private const val TAG = "BleConnectionManager"
        private const val RSSI_POLL_INTERVAL_MS = 5000L
    }
}
