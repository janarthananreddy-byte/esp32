package com.ridedial.ui.theme

import androidx.compose.ui.graphics.Color

/**
 * Design tokens lifted verbatim from docs/DESIGN_SPEC.md "Design Tokens" —
 * the single source of truth shared with the on-device LVGL UI. Keep names
 * matching the spec's token names so the two UIs stay traceable to each
 * other.
 */
object RideDialColors {
    val Background = Color(0xFF000000)
    val CardSurface = Color(0xFF141518)
    val TrackSurface = Color(0xFF1D1E22)
    val RingTickTrack = Color(0xFF26272C)
    val Divider = Color(0xFF26262A)
    val TextPrimary = Color(0xFFF4F2EC)
    val TextSecondary = Color(0xFF9A9D9A)
    val TextTertiary = Color(0xFF5A5D62)
    val IdleDot = Color(0xFF3A3D42)

    val AccentDefault = Color(0xFF4CC38A)
    val AccentAlt1 = Color(0xFFFF7A2F)
    val AccentAlt2 = Color(0xFF5A9BFF)
    val AccentAlt3 = Color(0xFFD7FF3E)

    val SpeedZoneEasy = Color(0xFFFFC53D)
    val SpeedZoneSteady = Color(0xFF4CC38A)
    val SpeedZoneFast = Color(0xFFFF5C3A)

    val BluetoothBlue = Color(0xFF5A9BFF)
    val BtIconBgPairing = Color(0xFF10233F)
    val CloudGray = Color(0xFFAEB4BC)
    val ConnectingYellow = Color(0xFFFFC53D)
    val ConnectedGreen = Color(0xFF4CC38A)

    /** Preset accent color choices surfaced in the Settings color picker. */
    val AccentPresets = listOf(AccentDefault, AccentAlt1, AccentAlt2, AccentAlt3)
}

/** DESIGN_SPEC.md §"Ride Dashboard" speed-zone thresholds, km/h. */
enum class SpeedZone(val color: Color, val label: String) {
    EASY(RideDialColors.SpeedZoneEasy, "EASY"),
    STEADY(RideDialColors.SpeedZoneSteady, "STEADY"),
    FAST(RideDialColors.SpeedZoneFast, "FAST");

    companion object {
        /** `speed <= 18` EASY, `18.1..25` STEADY, `> 25` FAST (km/h; mph thresholds convert 1:1). */
        fun forSpeedKmh(speedKmh: Double): SpeedZone = when {
            speedKmh <= 18.0 -> EASY
            speedKmh <= 25.0 -> STEADY
            else -> FAST
        }
    }
}
