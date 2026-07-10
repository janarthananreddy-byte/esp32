package com.ridedial.ui.components

import androidx.compose.animation.animateColorAsState
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.PathEffect
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.unit.dp
import com.ridedial.ui.theme.RideDialColors
import com.ridedial.ui.theme.SpeedZone
import kotlin.math.PI
import kotlin.math.min

/**
 * Phone adaptation of the Ride Dashboard's outer speed ring
 * (DESIGN_SPEC.md §"Ride Dashboard"): a 200°-sweep segmented-tick ring
 * (`rotate(170deg)`, matching [START_ANGLE_DEG]/[SWEEP_ANGLE_DEG] below),
 * unfilled ticks in the track color, filled portion colored by the current
 * [SpeedZone] and animated over ~0.8s on change — same motion language as
 * the on-device LVGL ring, redrawn with Compose `Canvas` instead of LVGL
 * primitives.
 */
@Composable
fun SpeedRing(
    speedKmh: Double,
    zone: SpeedZone,
    modifier: Modifier = Modifier,
    maxSpeedKmh: Double = 45.0,
    strokeWidth: androidx.compose.ui.unit.Dp = 16.dp,
) {
    val targetFraction = (speedKmh / maxSpeedKmh).toFloat().coerceIn(0f, 1f)
    val animatedFraction by animateFloatAsState(
        targetValue = targetFraction,
        animationSpec = tween(800),
        label = "speedRingFraction",
    )
    val animatedColor by animateColorAsState(
        targetValue = zone.color,
        animationSpec = tween(800),
        label = "speedRingColor",
    )

    Canvas(modifier = modifier) {
        val strokePx = strokeWidth.toPx()
        val diameter = min(size.width, size.height) - strokePx
        val topLeft = Offset((size.width - diameter) / 2f, (size.height - diameter) / 2f)
        val arcSize = Size(diameter, diameter)
        val circumference = (PI * diameter).toFloat()
        val tickLength = circumference / TICK_COUNT
        val dashEffect = PathEffect.dashPathEffect(floatArrayOf(tickLength * 0.42f, tickLength * 0.58f), 0f)

        drawArc(
            color = RideDialColors.RingTickTrack,
            startAngle = START_ANGLE_DEG,
            sweepAngle = SWEEP_ANGLE_DEG,
            useCenter = false,
            topLeft = topLeft,
            size = arcSize,
            style = Stroke(width = strokePx, cap = StrokeCap.Round, pathEffect = dashEffect),
        )
        if (animatedFraction > 0f) {
            drawArc(
                color = animatedColor,
                startAngle = START_ANGLE_DEG,
                sweepAngle = SWEEP_ANGLE_DEG * animatedFraction,
                useCenter = false,
                topLeft = topLeft,
                size = arcSize,
                style = Stroke(width = strokePx, cap = StrokeCap.Round, pathEffect = dashEffect),
            )
        }
    }
}

private const val TICK_COUNT = 100f
private const val START_ANGLE_DEG = 170f
private const val SWEEP_ANGLE_DEG = 200f
