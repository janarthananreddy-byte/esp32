import SwiftUI

/// Settings — phone adaptation of docs/DESIGN_SPEC.md §4 "Settings Menu"
/// (Bluetooth / Brightness / Units / Night mode rows) expanded with the
/// full field set from the Settings characteristic (BLE_PROTOCOL.md §3.6),
/// plus phone-only sections (notification-type toggles, OTA, weather
/// refresh) that have no equivalent on the round device screen.
struct SettingsView: View {
    @EnvironmentObject private var bleManager: RideDialBLEManager
    @EnvironmentObject private var settingsStore: SettingsStore
    @EnvironmentObject private var otaManager: OTAManager
    @State private var showResetConfirmation = false

    var body: some View {
        NavigationStack {
            Form {
                deviceSection
                displaySection
                notificationsSection
                weatherSection
                firmwareSection
                dangerZoneSection
            }
            .scrollContentBackground(.hidden)
            .background(Color.rdBackground.ignoresSafeArea())
            .navigationTitle("Settings")
            .toolbarBackground(Color.rdBackground, for: .navigationBar)
            .toolbarBackground(.visible, for: .navigationBar)
        }
        .tint(Color(hexString: settingsStore.accentColorHex) ?? .rdAccentDefault)
    }

    // MARK: Device (mirrors BLE_PROTOCOL.md §3.6, written back on change)

    private var deviceSection: some View {
        Section {
            Toggle("Bluetooth", isOn: Binding(
                get: { settingsStore.bluetoothEnabled },
                set: { newValue in
                    settingsStore.bluetoothEnabled = newValue
                    pushSettings()
                }
            ))

            VStack(alignment: .leading) {
                HStack {
                    Text("Brightness")
                    Spacer()
                    Text("\(settingsStore.brightness)%").foregroundStyle(Color.rdTextSecondary)
                }
                Slider(
                    value: Binding(
                        get: { Double(settingsStore.brightness) },
                        set: { settingsStore.brightness = Int($0) }
                    ),
                    in: 0...100,
                    step: 1,
                    onEditingChanged: { editing in if !editing { pushSettings() } }
                )
            }

            Picker("Units", selection: Binding(
                get: { settingsStore.units },
                set: { settingsStore.units = $0; pushSettings() }
            )) {
                Text("Metric").tag(RideDialSettings.Units.metric)
                Text("Imperial").tag(RideDialSettings.Units.imperial)
            }

            Picker("Clock Format", selection: Binding(
                get: { settingsStore.clockFormat },
                set: { settingsStore.clockFormat = $0; pushSettings() }
            )) {
                Text("24-hour").tag(RideDialSettings.ClockFormat.h24)
                Text("12-hour").tag(RideDialSettings.ClockFormat.h12)
            }

            Picker("Night Mode", selection: Binding(
                get: { settingsStore.nightMode },
                set: { settingsStore.nightMode = $0; pushSettings() }
            )) {
                Text("Auto").tag(RideDialSettings.NightMode.auto)
                Text("On").tag(RideDialSettings.NightMode.on)
                Text("Off").tag(RideDialSettings.NightMode.off)
            }

            Stepper("Auto Sleep: \(settingsStore.autoSleepSec)s", value: Binding(
                get: { settingsStore.autoSleepSec },
                set: { settingsStore.autoSleepSec = $0; pushSettings() }
            ), in: 5...300, step: 5)

            Stepper("Screen Timeout: \(settingsStore.screenTimeoutSec)s", value: Binding(
                get: { settingsStore.screenTimeoutSec },
                set: { settingsStore.screenTimeoutSec = $0; pushSettings() }
            ), in: 10...600, step: 10)
        } header: {
            Text("Device")
        } footer: {
            Text("Changes are written to the head unit's Settings characteristic and echoed back once applied (BLE_PROTOCOL.md §3.6).")
        }
        .listRowBackground(Color.rdCardSurface)
    }

    // MARK: Display (accent color)

    private var displaySection: some View {
        Section("Accent Color") {
            HStack(spacing: 16) {
                ForEach(Array(zip(Color.rdAccentChoices, Color.rdAccentChoiceHexStrings)), id: \.1) { color, hex in
                    Circle()
                        .fill(color)
                        .frame(width: 32, height: 32)
                        .overlay(
                            Circle()
                                .strokeBorder(Color.rdTextPrimary, lineWidth: settingsStore.accentColorHex.caseInsensitiveCompare(hex) == .orderedSame ? 2 : 0)
                        )
                        .onTapGesture {
                            settingsStore.accentColorHex = hex
                            pushSettings()
                        }
                }
            }
            .padding(.vertical, 4)
        }
        .listRowBackground(Color.rdCardSurface)
    }

    // MARK: Notifications (phone-only toggles gating NotificationRelay.send)

    private var notificationsSection: some View {
        Section {
            ForEach(NotificationPayload.Kind.allCases) { kind in
                Toggle(kind.displayName, isOn: Binding(
                    get: { settingsStore.enabledNotificationTypes.contains(kind) },
                    set: { isOn in
                        if isOn {
                            settingsStore.enabledNotificationTypes.insert(kind)
                        } else {
                            settingsStore.enabledNotificationTypes.remove(kind)
                        }
                    }
                ))
            }
        } header: {
            Text("Notifications")
        } footer: {
            Text("iOS does not allow apps to read other apps' notifications the way Android's NotificationListenerService can. These toggles gate what the Share Extension is allowed to relay to the device — see ios/README.md for the full explanation.")
        }
        .listRowBackground(Color.rdCardSurface)
    }

    // MARK: Weather

    private var weatherSection: some View {
        Section("Weather") {
            Stepper("Refresh every \(settingsStore.weatherRefreshIntervalMin) min", value: $settingsStore.weatherRefreshIntervalMin, in: 5...60, step: 5)
        }
        .listRowBackground(Color.rdCardSurface)
    }

    // MARK: Firmware / OTA

    private var firmwareSection: some View {
        Section {
            HStack {
                Text("Model")
                Spacer()
                Text(bleManager.deviceInfo?.model ?? "—").foregroundStyle(Color.rdTextSecondary)
            }
            HStack {
                Text("Firmware")
                Spacer()
                Text(bleManager.deviceInfo?.firmware ?? "—").foregroundStyle(Color.rdTextSecondary)
            }
            HStack {
                Text("Serial")
                Spacer()
                Text(bleManager.deviceInfo?.serial ?? "—").foregroundStyle(Color.rdTextSecondary)
            }

            TextField("Firmware URL", text: $settingsStore.otaFirmwareURLString)
                .textInputAutocapitalization(.never)
                .autocorrectionDisabled()
                .keyboardType(.URL)

            switch otaManager.phase {
            case .idle:
                Button("Start Update") { startOTA() }
                    .disabled(URL(string: settingsStore.otaFirmwareURLString) == nil)
            case let .downloading(progress):
                otaProgressRow(label: "Downloading firmware", progress: progress)
            case let .transferring(progress):
                otaProgressRow(label: "Transferring to device", progress: progress)
            case .awaitingDeviceVerification:
                otaProgressRow(label: "Device verifying…", progress: 1)
            case let .success(version):
                Label("Updated to \(version)", systemImage: "checkmark.circle.fill")
                    .foregroundStyle(Color.rdConnectedGreen)
            case let .failed(message):
                VStack(alignment: .leading, spacing: 4) {
                    Label(message, systemImage: "exclamationmark.triangle.fill")
                        .foregroundStyle(Color.rdSpeedFast)
                    Button("Retry", action: startOTA)
                }
            }

            if showAbortButton {
                Button("Abort", role: .destructive) { otaManager.abort() }
            }
        } header: {
            Text("Firmware")
        } footer: {
            Text("Downloads a firmware image and streams it to the device over the OTA Control + OTA Data characteristics (BLE_PROTOCOL.md §3.9).")
        }
        .listRowBackground(Color.rdCardSurface)
    }

    private var showAbortButton: Bool {
        switch otaManager.phase {
        case .idle, .success: return false
        default: return true
        }
    }

    private func otaProgressRow(label: String, progress: Double) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            Text(label)
            ProgressView(value: progress)
        }
    }

    private func startOTA() {
        guard let url = URL(string: settingsStore.otaFirmwareURLString) else { return }
        otaManager.startUpdate(firmwareURL: url, version: "unspecified")
    }

    // MARK: Danger zone

    private var dangerZoneSection: some View {
        Section {
            Button("Reset Device Settings", role: .destructive) {
                showResetConfirmation = true
            }
        } footer: {
            Text("BLE_PROTOCOL.md has no dedicated factory-reset command — this restores the app's default settings values and writes the full object back to the device, which is the only device-facing 'reset' the protocol supports today.")
        }
        .listRowBackground(Color.rdCardSurface)
        .confirmationDialog("Reset all device settings to defaults?", isPresented: $showResetConfirmation, titleVisibility: .visible) {
            Button("Reset", role: .destructive) { resetToDefaults() }
            Button("Cancel", role: .cancel) {}
        }
    }

    private func resetToDefaults() {
        settingsStore.theme = .dark
        settingsStore.brightness = 80
        settingsStore.units = .metric
        settingsStore.clockFormat = .h24
        settingsStore.autoSleepSec = 30
        settingsStore.screenTimeoutSec = 60
        settingsStore.accentColorHex = "#4cc38a"
        settingsStore.nightMode = .auto
        settingsStore.bluetoothEnabled = true
        pushSettings()
    }

    private func pushSettings() {
        bleManager.writeSettings(settingsStore.asDeviceSettings())
    }
}
