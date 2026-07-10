package com.ridedial.ui.theme

import androidx.compose.material3.Typography
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.sp

/**
 * DESIGN_SPEC.md specifies Barlow Condensed (600/700) for numerals/clock and
 * Archivo (400-800) for labels/body. Those font files ship with the
 * firmware's LVGL font build (`firmware/src/ui/theme/fonts/`) but aren't
 * vendored into this module — add them under `app/src/main/res/font/` and
 * swap [FontFamily.Default]/[FontFamily.SansSerif] below for
 * `FontFamily(Font(R.font.barlow_condensed_bold))` etc. when the actual
 * `.ttf` assets are available. Using the platform condensed/default
 * families here keeps the module buildable without binary font assets
 * while preserving the same weight/size hierarchy.
 */
private val NumeralFontFamily = FontFamily.SansSerif
private val LabelFontFamily = FontFamily.Default

val RideDialTypography = Typography(
    displayLarge = TextStyle(
        fontFamily = NumeralFontFamily,
        fontWeight = FontWeight.Bold,
        fontSize = 64.sp,
        letterSpacing = 0.02.em(),
    ),
    displayMedium = TextStyle(
        fontFamily = NumeralFontFamily,
        fontWeight = FontWeight.Bold,
        fontSize = 44.sp,
    ),
    headlineLarge = TextStyle(
        fontFamily = NumeralFontFamily,
        fontWeight = FontWeight.Bold,
        fontSize = 34.sp,
    ),
    headlineMedium = TextStyle(
        fontFamily = NumeralFontFamily,
        fontWeight = FontWeight.SemiBold,
        fontSize = 26.sp,
    ),
    titleLarge = TextStyle(
        fontFamily = LabelFontFamily,
        fontWeight = FontWeight.SemiBold,
        fontSize = 20.sp,
    ),
    titleMedium = TextStyle(
        fontFamily = LabelFontFamily,
        fontWeight = FontWeight.SemiBold,
        fontSize = 16.sp,
    ),
    bodyLarge = TextStyle(
        fontFamily = LabelFontFamily,
        fontWeight = FontWeight.Normal,
        fontSize = 16.sp,
    ),
    bodyMedium = TextStyle(
        fontFamily = LabelFontFamily,
        fontWeight = FontWeight.Normal,
        fontSize = 14.sp,
    ),
    labelLarge = TextStyle(
        fontFamily = LabelFontFamily,
        fontWeight = FontWeight.SemiBold,
        fontSize = 14.sp,
    ),
    labelMedium = TextStyle(
        fontFamily = LabelFontFamily,
        fontWeight = FontWeight.SemiBold,
        fontSize = 12.sp,
        letterSpacing = 0.2.em(),
    ),
    labelSmall = TextStyle(
        fontFamily = LabelFontFamily,
        fontWeight = FontWeight.SemiBold,
        fontSize = 10.sp,
        letterSpacing = 0.3.em(),
    ),
)

/** Small helper: DESIGN_SPEC.md gives letter-spacing in em, Compose's TextUnit needs a bit of glue. */
private fun Double.em() = androidx.compose.ui.unit.TextUnit(this.toFloat(), androidx.compose.ui.unit.TextUnitType.Em)
