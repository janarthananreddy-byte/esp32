package com.ridedial.navigation

import com.ridedial.ble.BleConnectionManager
import com.ridedial.domain.model.NavState
import javax.inject.Inject
import javax.inject.Singleton

@Singleton
class NavigationRelayImpl @Inject constructor(
    private val bleConnectionManager: BleConnectionManager,
) : NavigationRelay {
    override suspend fun pushNavUpdate(state: NavState): Boolean = bleConnectionManager.writeNavigation(state)

    override suspend fun clearNav(): Boolean = bleConnectionManager.writeNavigation(NavState.cleared())
}
