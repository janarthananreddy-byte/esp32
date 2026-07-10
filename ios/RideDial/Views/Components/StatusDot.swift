import SwiftUI

/// The 8px status dot used on Pairing/Settings rows:
/// green = connected, yellow = connecting, dim gray = idle/paired-off
/// (docs/DESIGN_SPEC.md §5 Bluetooth Pairing).
struct StatusDot: View {
    enum Status: Equatable { case connected, connecting, idle }

    let status: Status

    private var color: Color {
        switch status {
        case .connected: return .rdConnectedGreen
        case .connecting: return .rdConnectingYellow
        case .idle: return .rdIdleDot
        }
    }

    var body: some View {
        Circle()
            .fill(color)
            .frame(width: 8, height: 8)
            .animation(.easeInOut(duration: 0.3), value: status)
    }
}
