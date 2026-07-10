package com.ridedial.ui.components

import androidx.compose.foundation.Canvas
import androidx.compose.material3.MaterialTheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.unit.dp
import com.ridedial.ui.theme.RideDialColors

data class RoutePoint(val lat: Double, val lng: Double)

/**
 * Lightweight Canvas-drawn polyline of a ride's recorded lat/lng samples —
 * deliberately not the Google Maps SDK/API-key dependency, per
 * ARCHITECTURE.md's guidance to keep the Ride History detail map buildable
 * without secrets. Projects points to a simple equirectangular fit inside
 * the canvas bounds (adequate for the short spans of a single ride; not a
 * general-purpose map projection).
 */
@Composable
fun RoutePolyline(
    points: List<RoutePoint>,
    modifier: Modifier = Modifier,
    strokeColor: Color = MaterialTheme.colorScheme.primary,
) {
    Canvas(modifier = modifier) {
        if (points.size < 2) return@Canvas
        val lats = points.map { it.lat }
        val lngs = points.map { it.lng }
        val minLat = lats.min()
        val maxLat = lats.max()
        val minLng = lngs.min()
        val maxLng = lngs.max()
        val latSpan = (maxLat - minLat).takeIf { it > 1e-9 } ?: 1.0
        val lngSpan = (maxLng - minLng).takeIf { it > 1e-9 } ?: 1.0
        val padding = 20.dp.toPx()

        fun project(lat: Double, lng: Double): Offset {
            val x = padding + ((lng - minLng) / lngSpan) * (size.width - 2 * padding)
            // Latitude increases northward; canvas y increases downward, so invert.
            val y = padding + (1 - (lat - minLat) / latSpan) * (size.height - 2 * padding)
            return Offset(x.toFloat(), y.toFloat())
        }

        val path = Path().apply {
            val first = project(points.first().lat, points.first().lng)
            moveTo(first.x, first.y)
            for (point in points.drop(1)) {
                val offset = project(point.lat, point.lng)
                lineTo(offset.x, offset.y)
            }
        }
        drawPath(
            path = path,
            color = strokeColor,
            style = Stroke(width = 4.dp.toPx(), cap = StrokeCap.Round, join = StrokeJoin.Round),
        )
        val start = project(points.first().lat, points.first().lng)
        val end = project(points.last().lat, points.last().lng)
        drawCircle(color = RideDialColors.SpeedZoneSteady, radius = 5.dp.toPx(), center = start)
        drawCircle(color = RideDialColors.SpeedZoneFast, radius = 5.dp.toPx(), center = end)
    }
}
