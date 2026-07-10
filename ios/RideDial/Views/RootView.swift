import SwiftUI

/// Top-level 4-tab shell: Pairing, Dashboard, Ride History, Settings —
/// the four companion-phone screens called for in ARCHITECTURE.md's iOS
/// module layout (adapted from the device's round-screen boot/start/
/// dashboard/settings/bluetooth screens to a rectangular phone UI
/// following Apple HIG, not a pixel port of the 412x412 canvas).
struct RootView: View {
    @EnvironmentObject private var bleManager: RideDialBLEManager
    @EnvironmentObject private var settingsStore: SettingsStore

    var body: some View {
        TabView {
            PairingView()
                .tabItem { Label("Pairing", systemImage: "dot.radiowaves.left.and.right") }

            DashboardView()
                .tabItem { Label("Dashboard", systemImage: "speedometer") }

            RideHistoryView()
                .tabItem { Label("History", systemImage: "list.bullet.rectangle") }

            SettingsView()
                .tabItem { Label("Settings", systemImage: "gearshape") }
        }
        .tint(Color(hexString: settingsStore.accentColorHex) ?? .rdAccentDefault)
        .preferredColorScheme(.dark)
    }
}
