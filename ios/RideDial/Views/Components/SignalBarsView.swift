import SwiftUI

/// Renders RSSI as a 4-bar signal-strength glyph for the Pairing screen.
struct SignalBarsView: View {
    let rssi: Int?

    private var filledBars: Int {
        guard let rssi else { return 0 }
        switch rssi {
        case ..<(-90): return 1
        case -90 ..< -75: return 2
        case -75 ..< -60: return 3
        default: return 4
        }
    }

    var body: some View {
        HStack(alignment: .bottom, spacing: 2) {
            ForEach(0..<4, id: \.self) { index in
                RoundedRectangle(cornerRadius: 1)
                    .fill(index < filledBars ? Color.rdConnectedGreen : Color.rdRingTickTrack)
                    .frame(width: 3, height: CGFloat(6 + index * 4))
            }
        }
        .animation(.easeInOut(duration: 0.3), value: filledBars)
        .accessibilityElement()
        .accessibilityLabel(rssi.map { "Signal strength \($0) dBm" } ?? "Signal strength unknown")
    }
}
