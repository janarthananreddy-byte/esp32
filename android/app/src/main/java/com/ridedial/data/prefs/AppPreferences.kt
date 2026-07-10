package com.ridedial.data.prefs

import com.ridedial.domain.model.NotificationType

/**
 * Local app preferences persisted via Jetpack DataStore — distinct from
 * [com.ridedial.domain.model.RideDialSettings], which mirrors the
 * *device's* Settings characteristic (device is source of truth for
 * on-device display settings; this is phone-app-only state such as which
 * device to auto-reconnect to and which notification types to relay).
 */
data class AppPreferences(
    val theme: String = "dark",
    val accentColor: String = "#4cc38a",
    val units: String = "metric",
    val clockFormat: String = "24h",
    val lastDeviceAddress: String? = null,
    val enabledNotificationTypes: Set<String> = DEFAULT_ENABLED_NOTIFICATION_TYPES,
    val weatherPollMinutes: Int = 15,
    val otaManifestUrl: String? = null,
) {
    companion object {
        val DEFAULT_ENABLED_NOTIFICATION_TYPES: Set<String> =
            NotificationType.entries.map { it.wire }.toSet()
    }
}
