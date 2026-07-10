package com.ridedial.ui.navigation

import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Bluetooth
import androidx.compose.material.icons.filled.History
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material.icons.filled.Speed
import androidx.compose.ui.graphics.vector.ImageVector

/** The four top-level screens (bottom nav) from ARCHITECTURE.md's Android UI list. */
sealed class RideDialDestination(val route: String, val label: String, val icon: ImageVector) {
    data object Pairing : RideDialDestination("pairing", "Pair", Icons.Filled.Bluetooth)
    data object Dashboard : RideDialDestination("dashboard", "Ride", Icons.Filled.Speed)
    data object History : RideDialDestination("history", "History", Icons.Filled.History)
    data object Settings : RideDialDestination("settings", "Settings", Icons.Filled.Settings)

    companion object {
        val bottomNavItems = listOf(Pairing, Dashboard, History, Settings)
    }
}

/** Ride History detail (per-ride map + stats), not a bottom-nav destination. */
const val RIDE_DETAIL_ROUTE = "history/{rideId}"
fun rideDetailRoute(rideId: Long) = "history/$rideId"
const val RIDE_ID_ARG = "rideId"
