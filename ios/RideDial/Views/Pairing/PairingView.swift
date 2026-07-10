import SwiftUI

/// Pairing screen — adapted from docs/DESIGN_SPEC.md §5 "Bluetooth
/// Pairing" (Ø54px icon chip, scanning status line, device list with
/// status dot + RSSI, "tap to pair / hold to forget" footer) to a
/// NavigationStack-based phone layout.
struct PairingView: View {
    @EnvironmentObject private var bleManager: RideDialBLEManager
    @State private var pulse = false
    @State private var deviceToForget: DiscoveredDevice?

    var body: some View {
        NavigationStack {
            ZStack {
                Color.rdBackground.ignoresSafeArea()
                VStack(spacing: 28) {
                    header
                    statusLine
                    if bleManager.discoveredDevices.isEmpty {
                        emptyState
                    } else {
                        deviceList
                    }
                    Spacer()
                    footer
                }
                .padding(.top, 32)
            }
            .navigationTitle("Bluetooth")
            .navigationBarTitleDisplayMode(.inline)
            .toolbarBackground(Color.rdBackground, for: .navigationBar)
            .toolbarBackground(.visible, for: .navigationBar)
            .onAppear {
                if bleManager.connectionState == .disconnected {
                    bleManager.startScan()
                }
                withAnimation(.easeOut(duration: 1.4).repeatForever(autoreverses: false)) {
                    pulse = true
                }
            }
            .onDisappear {
                bleManager.stopScan()
            }
            .confirmationDialog(
                "Forget \(deviceToForget?.name ?? "this device")?",
                isPresented: Binding(get: { deviceToForget != nil }, set: { if !$0 { deviceToForget = nil } }),
                titleVisibility: .visible
            ) {
                Button("Forget & Open Bluetooth Settings", role: .destructive) {
                    bleManager.forgetAndOpenSystemSettings()
                    deviceToForget = nil
                }
                Button("Cancel", role: .cancel) { deviceToForget = nil }
            } message: {
                Text("iOS doesn't let apps unpair a Bluetooth device directly. This opens Settings > Bluetooth, where you can forget it.")
            }
        }
    }

    private var header: some View {
        ZStack {
            Circle()
                .fill(Color.rdBTIconBg)
                .frame(width: 54, height: 54)
            Image(systemName: "dot.radiowaves.left.and.right")
                .foregroundStyle(Color.rdBluetoothBlue)
                .font(.system(size: 22, weight: .semibold))
            if bleManager.connectionState == .scanning || bleManager.connectionState.isBusyConnecting {
                Circle()
                    .stroke(Color.rdBluetoothBlue.opacity(0.4), lineWidth: 2)
                    .frame(width: 54, height: 54)
                    .scaleEffect(pulse ? 1.7 : 1)
                    .opacity(pulse ? 0 : 0.5)
            }
        }
    }

    private var statusLine: some View {
        Text(statusText)
            .font(RideDialFont.microLabel())
            .foregroundStyle(Color.rdTextSecondary)
            .textCase(.uppercase)
            .tracking(1.5)
            .animation(.easeInOut, value: statusText)
    }

    private var statusText: String {
        switch bleManager.connectionState {
        case .scanning: return "Scanning for devices"
        case .connecting, .discoveringServices:
            return "Connecting to \(bleManager.connectedPeripheralName ?? "device")…"
        case .connected:
            return "Connected to \(bleManager.connectedPeripheralName ?? "device")"
        case .poweredOff: return "Turn on Bluetooth to pair"
        case .unauthorized: return "Enable Bluetooth access in Settings"
        default: return "Not connected"
        }
    }

    private var emptyState: some View {
        VStack(spacing: 8) {
            ProgressView()
                .tint(Color.rdBluetoothBlue)
            Text("Looking for RideDial devices nearby…")
                .font(RideDialFont.archivo(13))
                .foregroundStyle(Color.rdTextTertiary)
        }
        .padding(.top, 24)
    }

    private var deviceList: some View {
        VStack(spacing: 8) {
            ForEach(bleManager.discoveredDevices.sorted(by: { $0.rssi > $1.rssi })) { device in
                deviceRow(device)
            }
        }
        .padding(.horizontal, 24)
    }

    private func deviceRow(_ device: DiscoveredDevice) -> some View {
        let isThisConnected = bleManager.connectionState == .connected && bleManager.connectedPeripheralName == device.name
        let isThisConnecting = bleManager.connectionState.isBusyConnecting && bleManager.connectedPeripheralName == device.name

        return HStack(spacing: 12) {
            StatusDot(status: isThisConnected ? .connected : (isThisConnecting ? .connecting : .idle))
            Text(device.name)
                .font(RideDialFont.archivo(14, weight: .semibold))
                .foregroundStyle(Color.rdTextPrimary)
            Spacer()
            SignalBarsView(rssi: device.rssi)
            Text(isThisConnected ? "CONNECTED" : (isThisConnecting ? "CONNECTING…" : "PAIR"))
                .font(RideDialFont.archivo(11, weight: .semibold))
                .foregroundStyle(isThisConnected ? Color.rdConnectedGreen : (isThisConnecting ? Color.rdConnectingYellow : Color.rdTextTertiary))
        }
        .padding(.vertical, 13)
        .padding(.horizontal, 16)
        .background(Color.rdCardSurface)
        .clipShape(RoundedRectangle(cornerRadius: 14))
        .contentShape(Rectangle())
        .onTapGesture {
            withAnimation { bleManager.connect(to: device) }
        }
        .onLongPressGesture {
            deviceToForget = device
        }
    }

    private var footer: some View {
        Text("TAP TO PAIR · HOLD TO FORGET")
            .font(RideDialFont.archivo(11, weight: .semibold))
            .foregroundStyle(Color.rdTextTertiary)
            .padding(.bottom, 24)
    }
}
