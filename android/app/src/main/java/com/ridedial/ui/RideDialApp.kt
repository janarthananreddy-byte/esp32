package com.ridedial.ui

import androidx.compose.foundation.layout.padding
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.ui.Modifier
import androidx.navigation.NavDestination.Companion.hierarchy
import androidx.navigation.NavGraph.Companion.findStartDestination
import androidx.navigation.NavType
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import androidx.navigation.compose.currentBackStackEntryAsState
import androidx.navigation.compose.rememberNavController
import androidx.navigation.navArgument
import com.ridedial.ui.dashboard.DashboardScreen
import com.ridedial.ui.history.RideDetailScreen
import com.ridedial.ui.history.RideHistoryScreen
import com.ridedial.ui.navigation.RIDE_DETAIL_ROUTE
import com.ridedial.ui.navigation.RIDE_ID_ARG
import com.ridedial.ui.navigation.RideDialDestination
import com.ridedial.ui.navigation.rideDetailRoute
import com.ridedial.ui.pairing.PairingScreen
import com.ridedial.ui.settings.SettingsScreen

@Composable
fun RideDialApp() {
    val navController = rememberNavController()

    Scaffold(
        bottomBar = { RideDialBottomBar(navController) },
        containerColor = MaterialTheme.colorScheme.background,
    ) { innerPadding ->
        NavHost(
            navController = navController,
            startDestination = RideDialDestination.Dashboard.route,
            modifier = Modifier.padding(innerPadding),
        ) {
            composable(RideDialDestination.Pairing.route) { PairingScreen() }
            composable(RideDialDestination.Dashboard.route) { DashboardScreen() }
            composable(RideDialDestination.History.route) {
                RideHistoryScreen(onRideClick = { rideId -> navController.navigate(rideDetailRoute(rideId)) })
            }
            composable(
                route = RIDE_DETAIL_ROUTE,
                arguments = listOf(navArgument(RIDE_ID_ARG) { type = NavType.LongType }),
            ) {
                RideDetailScreen()
            }
            composable(RideDialDestination.Settings.route) { SettingsScreen() }
        }
    }
}

@Composable
private fun RideDialBottomBar(navController: androidx.navigation.NavHostController) {
    val backStackEntry by navController.currentBackStackEntryAsState()
    val currentDestination = backStackEntry?.destination

    NavigationBar {
        RideDialDestination.bottomNavItems.forEach { destination ->
            val selected = currentDestination?.hierarchy?.any { it.route == destination.route } == true
            NavigationBarItem(
                selected = selected,
                onClick = {
                    navController.navigate(destination.route) {
                        popUpTo(navController.graph.findStartDestination().id) { saveState = true }
                        launchSingleTop = true
                        restoreState = true
                    }
                },
                icon = { androidx.compose.material3.Icon(destination.icon, contentDescription = destination.label) },
                label = { Text(destination.label) },
            )
        }
    }
}
