import SwiftUI

/// Font tokens per docs/DESIGN_SPEC.md "Typography":
///   - Numerals/clock/big numbers: Barlow Condensed, weights 600/700
///   - Labels/body/UI text: Archivo, weights 400-800
///
/// Neither font ships with iOS, and this project intentionally has zero
/// third-party dependencies, so the actual Barlow Condensed / Archivo
/// `.ttf` files are NOT bundled here — drop them into
/// `RideDial/Resources/Fonts/` and register the filenames in Info.plist's
/// `UIAppFonts` array to get a pixel-exact match with the firmware/Android
/// UI. Until then, `Font.custom(_:size:)` silently falls back to the
/// system font when the named font isn't installed (this is standard
/// SwiftUI behavior, not a crash), so the app still renders correctly —
/// just with San Francisco standing in for Barlow Condensed/Archivo.
enum RideDialFont {
    static func barlowCondensed(_ size: CGFloat, weight: Font.Weight = .bold) -> Font {
        .custom("BarlowCondensed-\(weight.rideDialFileSuffix)", size: size, relativeTo: .largeTitle)
    }

    static func archivo(_ size: CGFloat, weight: Font.Weight = .semibold) -> Font {
        .custom("Archivo-\(weight.rideDialFileSuffix)", size: size, relativeTo: .body)
    }

    /// Micro-label style: 10-13px Archivo 600. Callers should additionally
    /// apply `.textCase(.uppercase)` and a wide `.tracking(...)` per spec.
    static func microLabel(_ size: CGFloat = 12) -> Font {
        archivo(size, weight: .semibold)
    }
}

extension Font.Weight {
    /// Best-effort mapping to the font-file naming convention used by the
    /// Barlow Condensed / Archivo family (Google Fonts distribution).
    var rideDialFileSuffix: String {
        switch self {
        case .regular: return "Regular"
        case .medium: return "Medium"
        case .semibold: return "SemiBold"
        case .bold: return "Bold"
        case .heavy, .black: return "Black"
        default: return "Regular"
        }
    }
}
