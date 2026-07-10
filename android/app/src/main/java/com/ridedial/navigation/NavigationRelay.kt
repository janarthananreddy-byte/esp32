package com.ridedial.navigation

import com.ridedial.domain.model.NavState

/**
 * Clean, directly-testable entry point for pushing turn-by-turn data to the
 * device over BLE (Navigation characteristic, §3.5, write-only). Any
 * turn-by-turn source can drive this — the best-effort
 * [MapsNotificationExtractor] wired into
 * [com.ridedial.notifications.RideDialNotificationListenerService] is one
 * caller, but a future first-party routing screen, a unit test, or a debug
 * menu can call [pushNavUpdate]/[clearNav] directly with no Android
 * framework dependency, which is the point of keeping this behind a plain
 * interface rather than baking BLE calls into the notification listener.
 */
interface NavigationRelay {
    suspend fun pushNavUpdate(state: NavState): Boolean
    suspend fun clearNav(): Boolean
}
