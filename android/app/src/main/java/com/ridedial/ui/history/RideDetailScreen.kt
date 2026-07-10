package com.ridedial.ui.history

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.unit.dp
import androidx.hilt.navigation.compose.hiltViewModel
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.ridedial.ui.components.RoutePoint
import com.ridedial.ui.components.RoutePolyline
import com.ridedial.ui.theme.RideDialColors
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

@Composable
fun RideDetailScreen(
    viewModel: RideDetailViewModel = hiltViewModel(),
) {
    val rideWithPoints by viewModel.ride.collectAsStateWithLifecycle()
    val ride = rideWithPoints?.ride

    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(24.dp),
    ) {
        Text(
            text = ride?.let { SimpleDateFormat("EEEE, MMM d yyyy · HH:mm", Locale.getDefault()).format(Date(it.date)) } ?: "Ride",
            style = MaterialTheme.typography.titleMedium,
            color = RideDialColors.TextPrimary,
        )

        val points = rideWithPoints?.points.orEmpty().map { RoutePoint(it.lat, it.lng) }
        if (points.size >= 2) {
            androidx.compose.foundation.layout.Box(
                modifier = Modifier
                    .padding(top = 16.dp)
                    .fillMaxWidth()
                    .aspectRatio(1.4f)
                    .clip(RoundedCornerShape(14.dp))
                    .background(RideDialColors.CardSurface),
            ) {
                RoutePolyline(points = points, modifier = Modifier.fillMaxSize().padding(12.dp))
            }
        } else {
            Text(
                "No GPS route recorded for this ride.",
                style = MaterialTheme.typography.bodyMedium,
                color = RideDialColors.TextTertiary,
                modifier = Modifier.padding(top = 16.dp),
            )
        }

        if (ride != null) {
            val unit = if (ride.units == "imperial") "mi" else "km"
            Row(
                modifier = Modifier
                    .padding(top = 24.dp)
                    .fillMaxWidth(),
                horizontalArrangement = androidx.compose.foundation.layout.Arrangement.SpaceBetween,
            ) {
                StatTile("DISTANCE", "%.2f %s".format(ride.distanceKm, unit))
                StatTile("AVG SPEED", "%.1f".format(ride.avgSpeedKmh))
                StatTile("MAX SPEED", "%.1f".format(ride.maxSpeedKmh))
            }
            Row(
                modifier = Modifier
                    .padding(top = 16.dp)
                    .fillMaxWidth(),
                horizontalArrangement = androidx.compose.foundation.layout.Arrangement.SpaceBetween,
            ) {
                StatTile("DURATION", formatDuration(ride.durationSec))
                StatTile("CALORIES", ride.calories.toString())
                StatTile("", "")
            }
        }
    }
}

@Composable
private fun StatTile(label: String, value: String) {
    Column(horizontalAlignment = Alignment.Start) {
        Text(text = value, style = MaterialTheme.typography.headlineMedium, color = RideDialColors.TextPrimary)
        Text(
            text = label,
            style = MaterialTheme.typography.labelSmall,
            color = RideDialColors.TextSecondary,
            modifier = Modifier.padding(top = 4.dp),
        )
    }
}

private fun formatDuration(totalSeconds: Long): String {
    val h = totalSeconds / 3600
    val m = (totalSeconds % 3600) / 60
    return if (h > 0) "${h}h ${m}m" else "${m}m"
}
