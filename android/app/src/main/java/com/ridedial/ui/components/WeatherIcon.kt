package com.ridedial.ui.components

import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Cloud
import androidx.compose.material.icons.filled.Grain
import androidx.compose.material.icons.filled.HelpOutline
import androidx.compose.material.icons.filled.WbSunny
import androidx.compose.material3.Icon
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import com.ridedial.domain.model.WeatherCondition
import com.ridedial.ui.theme.RideDialColors

/** DESIGN_SPEC.md status row: sun / cloud / rain-cloud glyphs, mutually exclusive by condition (§3.7). */
@Composable
fun WeatherIcon(condition: String?, modifier: Modifier = Modifier) {
    val match = WeatherCondition.entries.firstOrNull { it.wire == condition }
    val (icon, tint) = when (match) {
        WeatherCondition.SUNNY -> Icons.Filled.WbSunny to RideDialColors.SpeedZoneEasy
        WeatherCondition.CLOUDY -> Icons.Filled.Cloud to RideDialColors.CloudGray
        WeatherCondition.RAINY -> Icons.Filled.Grain to RideDialColors.BluetoothBlue
        null -> Icons.Filled.HelpOutline to RideDialColors.TextTertiary
    }
    Icon(imageVector = icon, contentDescription = condition ?: "unknown weather", tint = tint, modifier = modifier)
}
