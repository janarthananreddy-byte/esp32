package com.ridedial.ui.theme

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.platform.LocalView
import androidx.core.view.WindowCompat

/**
 * Maps docs/DESIGN_SPEC.md tokens onto a Material 3 [androidx.compose.material3.ColorScheme].
 * The design spec is dark-first (the on-device UI has no light variant), so
 * [darkTheme] defaults to true; the light branch is a best-effort
 * derivative for users who force light mode at the OS level, tinted with
 * the same accent.
 *
 * @param accentHex the live `accentColor` from device Settings (§3.6) /
 *   local prefs, e.g. `"#4cc38a"` — falls back to the design spec default.
 */
@Composable
fun RideDialTheme(
    darkTheme: Boolean = true,
    accentHex: String? = null,
    content: @Composable () -> Unit,
) {
    val accent = accentHex?.let { runCatching { Color(android.graphics.Color.parseColor(it)) }.getOrNull() }
        ?: RideDialColors.AccentDefault

    val colorScheme = if (darkTheme) {
        darkColorScheme(
            primary = accent,
            onPrimary = Color.Black,
            secondary = RideDialColors.BluetoothBlue,
            onSecondary = Color.Black,
            tertiary = RideDialColors.SpeedZoneFast,
            background = RideDialColors.Background,
            onBackground = RideDialColors.TextPrimary,
            surface = RideDialColors.CardSurface,
            onSurface = RideDialColors.TextPrimary,
            surfaceVariant = RideDialColors.TrackSurface,
            onSurfaceVariant = RideDialColors.TextSecondary,
            outline = RideDialColors.Divider,
            error = RideDialColors.SpeedZoneFast,
        )
    } else {
        lightColorScheme(
            primary = accent,
            secondary = RideDialColors.BluetoothBlue,
            tertiary = RideDialColors.SpeedZoneFast,
        )
    }

    val view = LocalView.current
    if (!view.isInEditMode) {
        androidx.compose.runtime.SideEffect {
            val window = (view.context as? android.app.Activity)?.window ?: return@SideEffect
            window.statusBarColor = colorScheme.background.toArgb()
            window.navigationBarColor = colorScheme.background.toArgb()
            WindowCompat.getInsetsController(window, view).isAppearanceLightStatusBars = !darkTheme
        }
    }

    MaterialTheme(
        colorScheme = colorScheme,
        typography = RideDialTypography,
        content = content,
    )
}

/** Convenience for screens that want to follow the system theme instead of the RideDial default (dark). */
@Composable
fun rememberFollowsSystemDarkTheme(): Boolean = isSystemInDarkTheme()
