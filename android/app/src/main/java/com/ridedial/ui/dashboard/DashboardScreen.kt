package com.ridedial.ui.dashboard

import androidx.compose.animation.animateColorAsState
import androidx.compose.animation.core.tween
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Bluetooth
import androidx.compose.material.icons.filled.PlayArrow
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.produceState
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.hilt.navigation.compose.hiltViewModel
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.ridedial.ble.ConnectionState
import com.ridedial.domain.model.RideSnapshot
import com.ridedial.ui.components.SpeedRing
import com.ridedial.ui.components.WeatherIcon
import com.ridedial.ui.theme.RideDialColors
import com.ridedial.ui.theme.SpeedZone
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import kotlinx.coroutines.delay

@Composable
fun DashboardScreen(
    viewModel: DashboardViewModel = hiltViewModel(),
) {
    val connectionState by viewModel.connectionState.collectAsStateWithLifecycle()
    val ride by viewModel.rideData.collectAsStateWithLifecycle()
    val battery by viewModel.battery.collectAsStateWithLifecycle()
    val music by viewModel.musicNowPlaying.collectAsStateWithLifecycle()

    val clock by rememberClock()
    val speedKmh = ride?.speed ?: 0.0
    val zone = SpeedZone.forSpeedKmh(speedKmh)
    val unitLabel = if (ride?.units == "imperial") "MPH" else "KM/H"

    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(24.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        // Status row: BT + weather + temperature (DESIGN_SPEC.md Ride Dashboard status row)
        Row(verticalAlignment = Alignment.CenterVertically) {
            val btColor by animateColorAsState(
                targetValue = if (connectionState is ConnectionState.Connected) RideDialColors.BluetoothBlue else RideDialColors.TextTertiary,
                animationSpec = tween(400),
                label = "btColor",
            )
            Icon(Icons.Filled.Bluetooth, contentDescription = "Bluetooth", tint = btColor, modifier = Modifier.size(16.dp))
            Spacer(Modifier.width(11.dp))
            WeatherIcon(condition = ride?.weather, modifier = Modifier.size(16.dp))
            Spacer(Modifier.width(6.dp))
            Text(
                text = ride?.temperature?.let { "${it.toInt()}°C" } ?: "--°",
                style = MaterialTheme.typography.labelLarge,
                color = RideDialColors.TextSecondary,
            )
        }

        Text(
            text = clock,
            style = MaterialTheme.typography.headlineLarge,
            color = RideDialColors.TextPrimary,
            modifier = Modifier.padding(top = 8.dp),
        )

        Box(
            modifier = Modifier
                .padding(top = 16.dp)
                .fillMaxWidth()
                .aspectRatio(1f),
            contentAlignment = Alignment.Center,
        ) {
            SpeedRing(
                speedKmh = speedKmh,
                zone = zone,
                modifier = Modifier.fillMaxSize(),
            )
            SpeedBlock(ride = ride, zone = zone, unitLabel = unitLabel, musicTrack = music?.track)
        }

        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(top = 12.dp),
            horizontalArrangement = Arrangement.Center,
        ) {
            StatColumn(
                value = formatDistance(ride?.distanceRemaining ?: ride?.distance),
                label = "DIST ${if (ride?.units == "imperial") "MI" else "KM"}",
                valueColor = RideDialColors.TextPrimary,
            )
            Box(
                modifier = Modifier
                    .padding(horizontal = 24.dp)
                    .width(1.dp)
                    .height(48.dp)
                    .background(RideDialColors.Divider),
            )
            StatColumn(
                value = formatDuration(ride?.segmentElapsedSec),
                label = "SEGMENT",
                valueColor = MaterialTheme.colorScheme.primary,
            )
        }

        Spacer(Modifier.height(8.dp))
        Row(horizontalArrangement = Arrangement.spacedBy(16.dp)) {
            Text(
                text = "RIDE TIME ${formatDuration(ride?.tripTimeSec)}",
                style = MaterialTheme.typography.labelSmall,
                color = RideDialColors.TextTertiary,
            )
            Text(
                text = "BATTERY ${battery?.level?.let { "$it%" } ?: "--"}",
                style = MaterialTheme.typography.labelSmall,
                color = RideDialColors.TextTertiary,
            )
        }
        Text(
            text = connectionStatusLabel(connectionState),
            style = MaterialTheme.typography.labelSmall,
            color = if (connectionState is ConnectionState.Connected) RideDialColors.ConnectedGreen else RideDialColors.TextTertiary,
            modifier = Modifier.padding(top = 4.dp),
        )
    }
}

private fun connectionStatusLabel(state: ConnectionState): String = when (state) {
    is ConnectionState.Connected -> "CONNECTED"
    is ConnectionState.Connecting, is ConnectionState.DiscoveringServices -> "CONNECTING…"
    is ConnectionState.Bonding -> "PAIRING…"
    is ConnectionState.Scanning -> "SCANNING…"
    is ConnectionState.Disconnected -> if (state.willAutoReconnect) "RECONNECTING…" else "DISCONNECTED"
    is ConnectionState.Failed -> "CONNECTION ERROR"
    ConnectionState.Idle -> "NOT CONNECTED"
}

@Composable
private fun SpeedBlock(ride: RideSnapshot?, zone: SpeedZone, unitLabel: String, musicTrack: String?) {
    val zoneColor by animateColorAsState(targetValue = zone.color, animationSpec = tween(800), label = "zoneColor")
    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Text(
            text = String.format(Locale.US, "%.1f", ride?.speed ?: 0.0),
            fontSize = 64.sp,
            color = zoneColor,
            style = MaterialTheme.typography.displayLarge,
        )
        Text(
            text = "SPEED $unitLabel · ${zone.label}",
            style = MaterialTheme.typography.labelMedium,
            color = RideDialColors.TextSecondary,
            modifier = Modifier.padding(top = 3.dp),
        )
        if (!musicTrack.isNullOrBlank()) {
            Row(
                modifier = Modifier.padding(top = 12.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Box(
                    modifier = Modifier
                        .size(24.dp)
                        .clip(CircleShape)
                        .background(RideDialColors.TrackSurface),
                    contentAlignment = Alignment.Center,
                ) {
                    Icon(Icons.Filled.PlayArrow, contentDescription = null, tint = RideDialColors.TextPrimary, modifier = Modifier.size(14.dp))
                }
                Spacer(Modifier.width(8.dp))
                Text(
                    text = musicTrack,
                    style = MaterialTheme.typography.labelLarge,
                    color = RideDialColors.TextPrimary,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                )
            }
        }
    }
}

@Composable
private fun StatColumn(value: String, label: String, valueColor: androidx.compose.ui.graphics.Color) {
    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Text(text = value, style = MaterialTheme.typography.headlineMedium, color = valueColor)
        Text(
            text = label,
            style = MaterialTheme.typography.labelSmall,
            color = RideDialColors.TextSecondary,
            modifier = Modifier.padding(top = 4.dp),
        )
    }
}

private fun formatDistance(km: Double?): String = if (km == null) "--" else String.format(Locale.US, "%.2f", km)

private fun formatDuration(seconds: Long?): String {
    if (seconds == null) return "--:--"
    val m = seconds / 60
    val s = seconds % 60
    return String.format(Locale.US, "%02d:%02d", m, s)
}

@Composable
private fun rememberClock() = produceState(initialValue = currentClockText()) {
    while (true) {
        value = currentClockText()
        delay(1000)
    }
}

private fun currentClockText(): String = SimpleDateFormat("HH:mm", Locale.getDefault()).format(Date())
