import CoreBluetooth
import Combine
import Foundation
import UIKit
import os.log

/// Central-role CoreBluetooth client for the RideDial head unit. This is
/// the single owner of the `CBCentralManager`/`CBPeripheral` pair; every
/// other module (Weather, Music, Navigation, Notifications, OTA) talks to
/// the device only through this class.
///
/// Threading: the central manager is created with `queue: nil`, which per
/// Apple's documentation means "dispatch events to the delegate on the
/// main queue." All `CBCentralManagerDelegate`/`CBPeripheralDelegate`
/// callbacks below are therefore guaranteed to already run on the main
/// thread, so `@Published` properties are mutated directly without any
/// `DispatchQueue.main.async`/`Task { @MainActor }` hopping.
///
/// Pairing: CoreBluetooth has no explicit "pair" call. Per
/// BLE_PROTOCOL.md §7, the very first read/write/subscribe against a
/// characteristic that requires an encrypted link transparently triggers
/// LE Secure Connections pairing at the OS level ("Just Works," since the
/// ESP32 has no display/keyboard for numeric-comparison). There is
/// nothing app-level to implement for pairing itself — this class only
/// needs to react to `didFailToConnect`/error callbacks if pairing is
/// rejected by the user or fails.
///
/// Auto-reconnect: on Bluetooth power-on we first try
/// `retrieveConnectedPeripherals` (e.g. already connected via system UI),
/// then `retrievePeripherals(withIdentifiers:)` using the last-bonded
/// peripheral's UUID persisted in `UserDefaults` — the Apple-recommended
/// pattern instead of re-scanning every launch (BLE_PROTOCOL.md §6). We
/// only fall back to `scanForPeripherals` when there is no known device or
/// the user explicitly opens the Pairing screen.
///
/// Background restoration: passing `CBCentralManagerOptionRestoreIdentifierKey`
/// lets iOS relaunch the app in the background to deliver
/// `didConnect`/notify callbacks after the system silently reconnects to a
/// bonded peripheral. `RideDialAppDelegate` creates this manager eagerly
/// in `application(_:didFinishLaunchingWithOptions:)` (rather than lazily
/// from a SwiftUI view) specifically so it exists in time to receive
/// `willRestoreState` on a background relaunch.
final class RideDialBLEManager: NSObject, ObservableObject {
    /// Single shared instance. `RideDialAppDelegate` touches this in its
    /// own `init` (a stored-property initializer runs before
    /// `application(_:didFinishLaunchingWithOptions:)`), which is what
    /// guarantees the `CBCentralManager` — and its background restoration
    /// identifier — exists early enough to catch a background relaunch.
    /// `RideDialApp.init()` reads the same instance rather than reaching
    /// through `UIApplication.shared.delegate`, which is a more fragile
    /// way to share it given SwiftUI's App-lifecycle initialization order.
    static let shared = RideDialBLEManager()

    static let restoreIdentifier = "com.ridedial.ble.central-restore"
    private static let lastPeripheralIDKey = "com.ridedial.ble.lastPeripheralID"

    // MARK: Published state

    @Published private(set) var connectionState: BLEConnectionState = .disconnected
    @Published private(set) var discoveredDevices: [DiscoveredDevice] = []
    @Published private(set) var connectedPeripheralName: String?
    @Published private(set) var rssi: Int?
    @Published private(set) var deviceInfo: DeviceInfo?
    @Published private(set) var battery: BatteryStatus?
    @Published private(set) var rideSnapshot: RideSnapshot?
    @Published private(set) var settings: RideDialSettings?
    @Published private(set) var otaProgress: OTAControlResponse?
    @Published private(set) var lastError: String?

    /// Fires for every incoming Music Control notification — both
    /// "nowPlaying" echoes and device-button "command" frames.
    /// Music/MusicBridge subscribes to route "command" frames to
    /// MPRemoteCommandCenter.
    let musicMessages = PassthroughSubject<MusicControlMessage, Never>()

    private var central: CBCentralManager!
    private var peripheral: CBPeripheral?
    private var characteristics: [CBUUID: CBCharacteristic] = [:]
    private var rssiTimer: Timer?
    private let log = Logger(subsystem: "com.ridedial.app", category: "BLE")

    override init() {
        super.init()
        central = CBCentralManager(
            delegate: self,
            queue: nil,
            options: [
                CBCentralManagerOptionRestoreIdentifierKey: Self.restoreIdentifier,
                CBCentralManagerOptionShowPowerAlertKey: true,
            ]
        )
    }

    // MARK: Public API — scanning & connection

    func startScan() {
        guard central.state == .poweredOn else { return }
        discoveredDevices.removeAll()
        connectionState = .scanning
        // Filtering by our own service UUID (rather than scanning for all
        // nearby peripherals) is both the efficient and the correct
        // approach per BLE_PROTOCOL.md §1 — the device advertises this
        // UUID specifically so apps can filter without connecting.
        central.scanForPeripherals(withServices: [RideDialGATT.service], options: [CBCentralManagerScanOptionAllowDuplicatesKey: true])
    }

    func stopScan() {
        central.stopScan()
        if connectionState == .scanning {
            connectionState = .disconnected
        }
    }

    func connect(to device: DiscoveredDevice) {
        stopScan()
        connectionState = .connecting
        beginConnecting(device.peripheral)
    }

    func disconnect() {
        guard let peripheral else { return }
        connectionState = .disconnecting
        central.cancelPeripheralConnection(peripheral)
    }

    /// Apps cannot programmatically unpair/unbond a BLE peripheral on iOS
    /// — there is no public CoreBluetooth API for it (unlike Android's
    /// `BluetoothDevice.removeBond`). The only user-facing "forget" path
    /// is the system Settings > Bluetooth screen, so we deep-link there
    /// and separately drop our own cached identifier so we stop
    /// attempting silent reconnects to a device the user just forgot.
    func forgetAndOpenSystemSettings() {
        UserDefaults.standard.removeObject(forKey: Self.lastPeripheralIDKey)
        disconnect()
        peripheral = nil
        connectedPeripheralName = nil
        deviceInfo = nil
        if let url = URL(string: UIApplication.openSettingsURLString) {
            UIApplication.shared.open(url)
        }
    }

    func readRSSI() {
        peripheral?.readRSSI()
    }

    // MARK: Public API — characteristic writes

    func writeWeather(_ payload: WeatherPayload) {
        write(payload, to: RideDialGATT.weather, encode: WeatherCodec.encode)
    }

    func writeNavigation(_ state: NavState) {
        write(state, to: RideDialGATT.navigation, encode: NavigationCodec.encode)
    }

    func writeNotification(_ payload: NotificationPayload) {
        write(payload, to: RideDialGATT.notifications, encode: NotificationCodec.encode)
    }

    func writeSettings(_ settings: RideDialSettings) {
        write(settings, to: RideDialGATT.settings, encode: SettingsCodec.encode)
    }

    func writeNowPlaying(_ nowPlaying: MusicNowPlaying) {
        write(nowPlaying, to: RideDialGATT.musicControl, encode: MusicControlCodec.encode)
    }

    func writeOTAControl(_ request: OTAControlRequest) {
        write(request, to: RideDialGATT.otaControl, encode: OTACodec.encode)
    }

    /// Used by OTA/OTAManager.swift for raw binary firmware chunks — no
    /// JSON codec involved; BLE_PROTOCOL.md §3.9 specifies this
    /// characteristic as "Write (no response)".
    func writeOTAData(_ chunk: Data) {
        guard let peripheral, let characteristic = characteristics[RideDialGATT.otaData] else { return }
        peripheral.writeValue(chunk, for: characteristic, type: .withoutResponse)
    }

    /// The maximum chunk size (bytes) the current link supports for
    /// `.withoutResponse` writes. OTAManager uses this to size OTA Data
    /// chunks instead of hardcoding `MTU - 3`.
    var maximumWriteLength: Int {
        peripheral?.maximumWriteValueLength(for: .withoutResponse) ?? 244
    }

    // MARK: Private helpers

    private func write<T>(_ value: T, to uuid: CBUUID, encode: (T) throws -> Data) {
        guard let peripheral, let characteristic = characteristics[uuid] else {
            log.error("Cannot write to \(uuid.uuidString, privacy: .public): not connected or characteristic not yet discovered")
            return
        }
        do {
            let data = try encode(value)
            // Prefer .withResponse when the characteristic supports it
            // (every JSON characteristic in the protocol table except OTA
            // Data, which only advertises writeWithoutResponse).
            let type: CBCharacteristicWriteType = characteristic.properties.contains(.write) ? .withResponse : .withoutResponse
            peripheral.writeValue(data, for: characteristic, type: type)
        } catch {
            log.error("Encode failed for \(uuid.uuidString, privacy: .public): \(String(describing: error), privacy: .public)")
        }
    }

    private func persist(_ peripheral: CBPeripheral) {
        UserDefaults.standard.set(peripheral.identifier.uuidString, forKey: Self.lastPeripheralIDKey)
    }

    private func attemptAutoReconnect() {
        guard central.state == .poweredOn else { return }
        // Already connected elsewhere (e.g. another app, or the system
        // reconnected it silently before we launched)?
        if let match = central.retrieveConnectedPeripherals(withServices: [RideDialGATT.service]).first {
            beginConnecting(match)
            return
        }
        // Known bonded device from a previous session?
        if let idString = UserDefaults.standard.string(forKey: Self.lastPeripheralIDKey),
           let uuid = UUID(uuidString: idString),
           let match = central.retrievePeripherals(withIdentifiers: [uuid]).first {
            beginConnecting(match)
            return
        }
        // No known device — leave it to the user to scan from the Pairing screen.
    }

    private func beginConnecting(_ peripheral: CBPeripheral) {
        self.peripheral = peripheral
        peripheral.delegate = self
        connectionState = .connecting
        central.connect(peripheral, options: [
            CBConnectPeripheralOptionNotifyOnConnectionKey: true,
            CBConnectPeripheralOptionNotifyOnDisconnectionKey: true,
        ])
    }

    private func startRSSIPolling() {
        rssiTimer?.invalidate()
        rssiTimer = Timer.scheduledTimer(withTimeInterval: 5, repeats: true) { [weak self] _ in
            self?.peripheral?.readRSSI()
        }
    }

    private func stopRSSIPolling() {
        rssiTimer?.invalidate()
        rssiTimer = nil
    }

    private func handleNotification(uuid: CBUUID, data: Data) {
        do {
            switch uuid {
            case RideDialGATT.deviceInfo:
                deviceInfo = try DeviceInfoCodec.decode(data)
            case RideDialGATT.battery:
                battery = try BatteryCodec.decode(data)
            case RideDialGATT.rideData:
                rideSnapshot = try RideDataCodec.decode(data)
            case RideDialGATT.musicControl:
                musicMessages.send(try MusicControlCodec.decode(data))
            case RideDialGATT.settings:
                settings = try SettingsCodec.decode(data)
            case RideDialGATT.otaControl:
                otaProgress = try OTACodec.decodeResponse(data)
            default:
                break
            }
        } catch {
            log.error("Decode failed for \(uuid.uuidString, privacy: .public): \(String(describing: error), privacy: .public)")
        }
    }
}

// MARK: - CBCentralManagerDelegate

extension RideDialBLEManager: CBCentralManagerDelegate {
    func centralManagerDidUpdateState(_ central: CBCentralManager) {
        switch central.state {
        case .poweredOn:
            if connectionState != .connected && !connectionState.isBusyConnecting {
                connectionState = .disconnected
            }
            attemptAutoReconnect()
        case .poweredOff:
            connectionState = .poweredOff
        case .unauthorized:
            connectionState = .unauthorized
        case .unsupported:
            connectionState = .unsupported
        default:
            connectionState = .disconnected
        }
    }

    /// Background-launch restoration entry point — see the class doc
    /// comment above and `RideDialAppDelegate`.
    func centralManager(_ central: CBCentralManager, willRestoreState dict: [String: Any]) {
        guard let peripherals = dict[CBCentralManagerRestoredStatePeripheralsKey] as? [CBPeripheral],
              let restored = peripherals.first else { return }
        peripheral = restored
        restored.delegate = self
        if restored.state == .connected {
            connectionState = .discoveringServices
            connectedPeripheralName = restored.name
            startRSSIPolling()
            restored.discoverServices([RideDialGATT.service])
        } else {
            connectionState = .connecting
        }
    }

    func centralManager(_ central: CBCentralManager, didDiscover peripheral: CBPeripheral, advertisementData: [String: Any], rssi RSSI: NSNumber) {
        let name = peripheral.name ?? (advertisementData[CBAdvertisementDataLocalNameKey] as? String) ?? "RideDial"
        if let index = discoveredDevices.firstIndex(where: { $0.id == peripheral.identifier }) {
            discoveredDevices[index].rssi = RSSI.intValue
        } else {
            discoveredDevices.append(DiscoveredDevice(id: peripheral.identifier, name: name, rssi: RSSI.intValue, peripheral: peripheral))
        }
    }

    func centralManager(_ central: CBCentralManager, didConnect peripheral: CBPeripheral) {
        connectionState = .discoveringServices
        connectedPeripheralName = peripheral.name
        persist(peripheral)
        startRSSIPolling()
        peripheral.discoverServices([RideDialGATT.service])
    }

    func centralManager(_ central: CBCentralManager, didFailToConnect peripheral: CBPeripheral, error: Error?) {
        lastError = error?.localizedDescription
        connectionState = .disconnected
    }

    func centralManager(_ central: CBCentralManager, didDisconnectPeripheral peripheral: CBPeripheral, error: Error?) {
        stopRSSIPolling()
        characteristics.removeAll()
        connectedPeripheralName = nil
        rssi = nil
        connectionState = .disconnected
        if error != nil {
            // Unexpected drop (out of range, device rebooted for OTA,
            // etc.) — retry via the same silent-reconnect path rather than
            // forcing the user back to the scan screen.
            attemptAutoReconnect()
        }
    }
}

// MARK: - CBPeripheralDelegate

extension RideDialBLEManager: CBPeripheralDelegate {
    func peripheral(_ peripheral: CBPeripheral, didDiscoverServices error: Error?) {
        guard let services = peripheral.services else { return }
        for service in services where service.uuid == RideDialGATT.service {
            peripheral.discoverCharacteristics(RideDialGATT.allCharacteristics, for: service)
        }
    }

    func peripheral(_ peripheral: CBPeripheral, didDiscoverCharacteristicsFor service: CBService, error: Error?) {
        guard let discovered = service.characteristics else { return }
        for characteristic in discovered {
            characteristics[characteristic.uuid] = characteristic
            if RideDialGATT.notifyCharacteristics.contains(characteristic.uuid), characteristic.properties.contains(.notify) {
                peripheral.setNotifyValue(true, for: characteristic)
            }
            if characteristic.properties.contains(.read) {
                peripheral.readValue(for: characteristic)
            }
        }
        connectionState = .connected
    }

    func peripheral(_ peripheral: CBPeripheral, didUpdateValueFor characteristic: CBCharacteristic, error: Error?) {
        guard error == nil, let data = characteristic.value else { return }
        handleNotification(uuid: characteristic.uuid, data: data)
    }

    func peripheral(_ peripheral: CBPeripheral, didReadRSSI RSSI: NSNumber, error: Error?) {
        guard error == nil else { return }
        rssi = RSSI.intValue
    }

    func peripheral(_ peripheral: CBPeripheral, didWriteValueFor characteristic: CBCharacteristic, error: Error?) {
        if let error {
            lastError = error.localizedDescription
        }
    }

    func peripheral(_ peripheral: CBPeripheral, didUpdateNotificationStateFor characteristic: CBCharacteristic, error: Error?) {
        if let error {
            log.error("Subscribe failed for \(characteristic.uuid.uuidString, privacy: .public): \(String(describing: error), privacy: .public)")
        }
    }
}
