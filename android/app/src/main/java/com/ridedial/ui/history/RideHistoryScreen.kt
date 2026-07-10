package com.ridedial.ui.history

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.hilt.navigation.compose.hiltViewModel
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.ridedial.data.local.RideEntity
import com.ridedial.ui.components.RideDialListRow
import com.ridedial.ui.theme.RideDialColors
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

@Composable
fun RideHistoryScreen(
    onRideClick: (Long) -> Unit,
    viewModel: RideHistoryViewModel = hiltViewModel(),
) {
    val rides by viewModel.rides.collectAsStateWithLifecycle()

    Column(modifier = Modifier.fillMaxSize().padding(24.dp)) {
        Text(
            "RIDE HISTORY",
            style = MaterialTheme.typography.labelSmall,
            color = RideDialColors.TextSecondary,
        )
        if (rides.isEmpty()) {
            Text(
                "No rides recorded yet.",
                style = MaterialTheme.typography.bodyMedium,
                color = RideDialColors.TextTertiary,
                modifier = Modifier.padding(top = 24.dp),
            )
        }
        LazyColumn(
            modifier = Modifier.padding(top = 16.dp),
            verticalArrangement = Arrangement.spacedBy(8.dp),
            contentPadding = PaddingValues(bottom = 24.dp),
        ) {
            items(rides, key = { it.id }) { ride ->
                RideRow(ride = ride, onClick = { onRideClick(ride.id) })
            }
        }
    }
}

@Composable
private fun RideRow(ride: RideEntity, onClick: () -> Unit) {
    val dateText = remember(ride.date) { SimpleDateFormat("MMM d, yyyy", Locale.getDefault()).format(Date(ride.date)) }
    val unit = if (ride.units == "imperial") "mi" else "km"
    RideDialListRow(
        title = dateText,
        onClick = onClick,
        trailing = {
            Column(horizontalAlignment = Alignment.End) {
                Text(
                    text = "%.2f %s".format(ride.distanceKm, unit),
                    style = MaterialTheme.typography.bodyMedium,
                    color = RideDialColors.TextPrimary,
                )
                Text(
                    text = "avg %.1f · max %.1f".format(ride.avgSpeedKmh, ride.maxSpeedKmh),
                    style = MaterialTheme.typography.labelSmall,
                    color = RideDialColors.TextSecondary,
                )
            }
        },
    )
}
