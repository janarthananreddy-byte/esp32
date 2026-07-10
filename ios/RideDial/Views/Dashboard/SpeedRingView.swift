import SwiftUI

/// A segmented speed-ring gauge inspired by docs/DESIGN_SPEC.md's Ride
/// Dashboard ring (100 ticks over a 200° arc, filled by current speed
/// zone, `maxSpeed = 45 km/h`). Deliberately simplified for a rectangular
/// phone screen rather than reproducing the round 412x412 device canvas's
/// exact 200°/170°-rotation SVG geometry pixel-for-pixel: this draws the
/// same tick-ring motif over a 260° arc (100° gap centered at the bottom)
/// using individually rotated `Capsule` ticks, which both reads cleanly
/// at phone size and animates smoothly via SwiftUI's implicit `Color`/
/// `Angle` interpolation (a plain `Canvas` redraw would cut instantly
/// instead of the "colors transition over 0.8s" behavior the spec calls
/// for).
struct SpeedRingView: View {
    let speedKmh: Double

    private let maxSpeedKmh: Double = 45 // DESIGN_SPEC.md ring-fill formula
    private let tickCount = 72
    private let arcDegrees: Double = 260
    private let startAngle: Double = 230 // degrees, clockwise from 12 o'clock; leaves the gap centered at 6 o'clock

    private var filledTicks: Int {
        let fraction = min(1, max(0, speedKmh / maxSpeedKmh))
        return Int((Double(tickCount) * fraction).rounded())
    }

    var body: some View {
        GeometryReader { proxy in
            let radius = min(proxy.size.width, proxy.size.height) / 2
            ZStack {
                ForEach(0..<tickCount, id: \.self) { index in
                    tick(index: index, radius: radius)
                }
            }
            .frame(width: proxy.size.width, height: proxy.size.height)
        }
    }

    private func tick(index: Int, radius: CGFloat) -> some View {
        let angleDegrees = startAngle + (arcDegrees / Double(tickCount - 1)) * Double(index)
        let isFilled = index < filledTicks
        let color = isFilled ? Color.speedZoneColor(speedKmh: speedKmh) : Color.rdRingTickTrack
        return Capsule()
            .fill(color)
            .frame(width: 4, height: 14)
            .offset(y: -radius + 7)
            .rotationEffect(.degrees(angleDegrees))
            .animation(.easeInOut(duration: 0.8), value: color)
    }
}
