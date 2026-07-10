import SwiftUI

/// Color tokens mirrored 1:1 from docs/DESIGN_SPEC.md "Design Tokens ->
/// Colors" table. Keep these in sync with the firmware's LVGL theme and
/// the Android Material 3 theme — all three should read as the same
/// product, just adapted to each platform's UI idioms.
extension Color {
    static let rdBackground = Color(hex: 0x000000)
    static let rdCardSurface = Color(hex: 0x141518)
    static let rdTrackSurface = Color(hex: 0x1d1e22)
    static let rdRingTickTrack = Color(hex: 0x26272c)
    static let rdDivider = Color(hex: 0x26262a)
    static let rdTextPrimary = Color(hex: 0xf4f2ec)
    static let rdTextSecondary = Color(hex: 0x9a9d9a)
    static let rdTextTertiary = Color(hex: 0x5a5d62)
    static let rdIdleDot = Color(hex: 0x3a3d42)

    static let rdAccentDefault = Color(hex: 0x4cc38a)
    static let rdAccentAlt1 = Color(hex: 0xff7a2f)
    static let rdAccentAlt2 = Color(hex: 0x5a9bff)
    static let rdAccentAlt3 = Color(hex: 0xd7ff3e)

    static let rdSpeedEasy = Color(hex: 0xffc53d)
    static let rdSpeedSteady = Color(hex: 0x4cc38a)
    static let rdSpeedFast = Color(hex: 0xff5c3a)

    static let rdBluetoothBlue = Color(hex: 0x5a9bff)
    static let rdBTIconBg = Color(hex: 0x10233f)
    static let rdCloudGray = Color(hex: 0xaeb4bc)
    static let rdConnectingYellow = Color(hex: 0xffc53d)
    static let rdConnectedGreen = Color(hex: 0x4cc38a)

    /// The four selectable accent colors from Settings > Accent Color, in
    /// the order they appear in docs/DESIGN_SPEC.md.
    static let rdAccentChoices: [Color] = [.rdAccentDefault, .rdAccentAlt1, .rdAccentAlt2, .rdAccentAlt3]
    static let rdAccentChoiceHexStrings = ["#4cc38a", "#ff7a2f", "#5a9bff", "#d7ff3e"]

    init(hex: UInt32, opacity: Double = 1) {
        let red = Double((hex >> 16) & 0xFF) / 255
        let green = Double((hex >> 8) & 0xFF) / 255
        let blue = Double(hex & 0xFF) / 255
        self.init(.sRGB, red: red, green: green, blue: blue, opacity: opacity)
    }

    /// Parses a "#rrggbb" string as persisted in `RideDialSettings.accentColor`.
    init?(hexString: String) {
        var trimmed = hexString.trimmingCharacters(in: .whitespacesAndNewlines)
        if trimmed.hasPrefix("#") { trimmed.removeFirst() }
        guard trimmed.count == 6, let value = UInt32(trimmed, radix: 16) else { return nil }
        self.init(hex: value)
    }

    /// Speed-zone color per docs/DESIGN_SPEC.md's Ride Dashboard rules:
    /// EASY <=18 km/h, STEADY 18.1-25 km/h, FAST >25 km/h.
    static func speedZoneColor(speedKmh: Double) -> Color {
        switch speedKmh {
        case ..<18.1: return .rdSpeedEasy
        case 18.1...25: return .rdSpeedSteady
        default: return .rdSpeedFast
        }
    }

    static func speedZoneLabel(speedKmh: Double) -> String {
        switch speedKmh {
        case ..<18.1: return "EASY"
        case 18.1...25: return "STEADY"
        default: return "FAST"
        }
    }
}
