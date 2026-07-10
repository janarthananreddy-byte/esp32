import SwiftUI

/// Ride Dashboard — the phone adaptation of docs/DESIGN_SPEC.md §3 "Ride
/// Dashboard (canonical — main screen)": status row (bluetooth · weather ·
/// temperature), clock, big speed number + zone label + music row, and a
/// DIST/SEGMENT stat row, wrapped around the `SpeedRingView` gauge. Also
/// surfaces battery and live connection status, which the round device
/// screen doesn't need room for but a phone companion screen should show.
struct DashboardView: View {
    @EnvironmentObject private var bleManager: RideDialBLEManager
    @EnvironmentObject private var musicBridge: MusicBridge
    @EnvironmentObject private var settingsStore: SettingsStore
    @State private var now = Date()

    private let clockTimer = Timer.publish(every: 1, on: .main, in: .common).autoconnect()

    private var snapshot: RideSnapshot? { bleManager.rideSnapshot }
    private var speed: Double { snapshot?.speed ?? 0 }

    var body: some View {
        NavigationStack {
            ZStack {
                Color.rdBackground.ignoresSafeArea()
                VStack(spacing: 0) {
                    connectionBanner
                    Spacer(minLength: 8)
                    ZStack {
                        SpeedRingView(speedKmh: speed)
                            .frame(width: 300, height: 300)
                        centerContent
                    }
                    Spacer(minLength: 8)
                    statRow
                        .padding(.bottom, 24)
                }
                .padding(.horizontal, 20)
            }
            .navigationTitle("Dashboard")
            .navigationBarTitleDisplayMode(.inline)
            .toolbarBackground(Color.rdBackground, for: .navigationBar)
            .toolbarBackground(.visible, for: .navigationBar)
        }
        .onReceive(clockTimer) { now = $0 }
    }

    // MARK: Connection banner (phone-only addition — battery + link state)

    private var connectionBanner: some View {
        HStack(spacing: 10) {
            Circle()
                .fill(bleManager.connectionState == .connected ? Color.rdConnectedGreen : Color.rdIdleDot)
                .frame(width: 8, height: 8)
            Text(bleManager.connectionState.displayText)
                .font(RideDialFont.archivo(12, weight: .semibold))
                .foregroundStyle(Color.rdTextSecondary)
            Spacer()
            if let battery = bleManager.battery {
                HStack(spacing: 4) {
                    Image(systemName: battery.charging ? "battery.100.bolt" : batteryGlyph(for: battery.level))
                        .foregroundStyle(battery.lowBattery ? Color.rdSpeedFast : Color.rdTextSecondary)
                    Text("\(battery.level)%")
                        .font(RideDialFont.archivo(12, weight: .semibold))
                        .foregroundStyle(Color.rdTextSecondary)
                }
            }
        }
        .padding(.top, 8)
        .animation(.easeInOut, value: bleManager.connectionState)
    }

    private func batteryGlyph(for level: Int) -> String {
        switch level {
        case ..<15: return "battery.0"
        case 15..<40: return "battery.25"
        case 40..<65: return "battery.50"
        case 65..<90: return "battery.75"
        default: return "battery.100"
        }
    }

    // MARK: Center content

    private var centerContent: some View {
        VStack(spacing: 10) {
            statusRow
            Text(now, format: .dateTime.hour().minute())
                .font(RideDialFont.barlowCondensed(34, weight: .bold))
                .foregroundStyle(Color.rdTextPrimary)

            VStack(spacing: 3) {
                Text(speed, format: .number.precision(.fractionLength(1)))
                    .font(RideDialFont.barlowCondensed(80, weight: .bold))
                    .foregroundStyle(Color.speedZoneColor(speedKmh: speed))
                    .contentTransition(.numericText())
                    .animation(.easeInOut(duration: 0.3), value: speed)

                (Text("SPEED \(unitsLabel) · ") + Text(Color.speedZoneLabel(speedKmh: speed)).foregroundColor(Color.speedZoneColor(speedKmh: speed)))
                    .font(RideDialFont.microLabel())
                    .foregroundStyle(Color.rdTextSecondary)
                    .tracking(2)
            }

            musicRow
        }
    }

    private var statusRow: some View {
        HStack(spacing: 11) {
            Image(systemName: "dot.radiowaves.left.and.right")
                .foregroundStyle(Color.rdBluetoothBlue)
            weatherIcon
            if let temperature = snapshot?.temperature {
                Text(temperature, format: .number.precision(.fractionLength(0)))
                    .font(RideDialFont.archivo(15, weight: .semibold)) + Text("°C")
                    .font(RideDialFont.archivo(15, weight: .semibold))
            }
        }
        .foregroundStyle(Color.rdTextSecondary)
        .font(RideDialFont.archivo(15, weight: .semibold))
    }

    private var weatherIcon: some View {
        Group {
            switch snapshot?.weather?.lowercased() {
            case "sunny": Image(systemName: "sun.max.fill").foregroundStyle(Color.rdSpeedEasy)
            case "rainy": Image(systemName: "cloud.rain.fill").foregroundStyle(Color.rdBluetoothBlue)
            case "cloudy": Image(systemName: "cloud.fill").foregroundStyle(Color.rdCloudGray)
            default: Image(systemName: "cloud.fill").foregroundStyle(Color.rdCloudGray).opacity(0.4)
            }
        }
    }

    private var musicRow: some View {
        Group {
            if let track = musicBridge.nowPlaying?.track ?? snapshot?.music {
                HStack(spacing: 8) {
                    ZStack {
                        Circle().fill(Color.rdTrackSurface).frame(width: 24, height: 24)
                        Image(systemName: (musicBridge.nowPlaying?.isPlaying ?? true) ? "play.fill" : "pause.fill")
                            .font(.system(size: 9))
                            .foregroundStyle(Color.rdTextPrimary)
                    }
                    Text(track)
                        .font(RideDialFont.archivo(13, weight: .semibold))
                        .foregroundStyle(Color.rdTextPrimary)
                        .lineLimit(1)
                        .truncationMode(.tail)
                        .frame(maxWidth: 180, alignment: .leading)
                }
                .padding(.top, 4)
            }
        }
    }

    private var unitsLabel: String {
        snapshot?.units == .imperial ? "MPH" : "KM/H"
    }

    // MARK: Bottom stat row

    private var statRow: some View {
        HStack(spacing: 36) {
            statColumn(
                value: snapshot?.distanceRemaining.map { String(format: "%.2f", $0) } ?? "--",
                label: "DIST \(snapshot?.units == .imperial ? "MI" : "KM")",
                color: .rdTextPrimary
            )
            Rectangle()
                .fill(Color.rdDivider)
                .frame(width: 1, height: 40)
            statColumn(
                value: formattedSegmentTime,
                label: "SEGMENT",
                color: Color(hexString: settingsStore.accentColorHex) ?? .rdAccentDefault
            )
        }
    }

    private var formattedSegmentTime: String {
        let seconds = snapshot?.segmentElapsedSec ?? 0
        return String(format: "%02d:%02d", seconds / 60, seconds % 60)
    }

    private func statColumn(value: String, label: String, color: Color) -> some View {
        VStack(spacing: 4) {
            Text(value)
                .font(RideDialFont.barlowCondensed(34, weight: .bold))
                .foregroundStyle(color)
            Text(label)
                .font(RideDialFont.archivo(10, weight: .semibold))
                .foregroundStyle(Color.rdTextSecondary)
                .tracking(1.5)
        }
    }
}
