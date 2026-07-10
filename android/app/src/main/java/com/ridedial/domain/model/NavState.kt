package com.ridedial.domain.model

import kotlinx.serialization.Serializable

/**
 * Mirrors BLE_PROTOCOL.md §3.5 — Navigation characteristic (Write only,
 * Phone→Device). Send `NavState(active = false)` to clear the on-device nav
 * overlay.
 */
@Serializable
data class NavState(
    val active: Boolean,
    val nextTurn: String? = null,
    val distanceM: Int? = null,
    val street: String? = null,
    val eta: String? = null,
    val etaMinutes: Int? = null,
) {
    companion object {
        fun cleared(): NavState = NavState(active = false)
    }
}

/** Wire values for [NavState.nextTurn]. */
enum class NavTurn(val wire: String) {
    LEFT("left"),
    RIGHT("right"),
    SLIGHT_LEFT("slight_left"),
    SLIGHT_RIGHT("slight_right"),
    UTURN("uturn"),
    STRAIGHT("straight"),
    ARRIVE("arrive"),
}
