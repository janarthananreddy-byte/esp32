package com.ridedial.ui.components

import androidx.compose.animation.animateColorAsState
import androidx.compose.animation.core.tween
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.width
import androidx.compose.material3.MaterialTheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.ridedial.ui.theme.RideDialColors

/** Signal-strength bars mapped from the raw RSSI (dBm) reported by [com.ridedial.ble.BleConnectionManager.rssi]. */
fun rssiToBarLevel(rssi: Int?): Int = when {
    rssi == null -> 0
    rssi >= -55 -> 4
    rssi >= -65 -> 3
    rssi >= -75 -> 2
    rssi >= -85 -> 1
    else -> 0
}

@Composable
fun RssiBars(
    rssi: Int?,
    modifier: Modifier = Modifier,
) {
    val level = rssiToBarLevel(rssi)
    val activeColor by animateColorAsState(
        targetValue = MaterialTheme.colorScheme.primary,
        animationSpec = tween(400),
        label = "rssiBarColor",
    )
    Row(
        modifier = modifier,
        horizontalArrangement = Arrangement.spacedBy(2.dp),
        verticalAlignment = Alignment.Bottom,
    ) {
        for (i in 0 until 4) {
            val barHeight = (5 + i * 3).dp
            androidx.compose.foundation.layout.Box(
                modifier = Modifier
                    .width(3.dp)
                    .height(barHeight)
                    .background(if (i < level) activeColor else RideDialColors.RingTickTrack),
            )
        }
    }
}
