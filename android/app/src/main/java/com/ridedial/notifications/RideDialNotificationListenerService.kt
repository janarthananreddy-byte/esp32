package com.ridedial.notifications

import android.app.Notification
import android.content.ComponentName
import android.content.Context
import android.service.notification.NotificationListenerService
import android.service.notification.StatusBarNotification
import com.ridedial.ble.BleConnectionManager
import com.ridedial.data.prefs.SettingsDataStore
import com.ridedial.domain.model.NotificationType
import com.ridedial.domain.model.PhoneNotification
import com.ridedial.navigation.MapsNotificationExtractor
import com.ridedial.navigation.NavigationRelay
import dagger.hilt.android.AndroidEntryPoint
import javax.inject.Inject
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.launch

/**
 * The app's single `NotificationListenerService`. It fans out to three
 * features rather than each owning its own listener service, so the user
 * only has to grant one "Notification access" toggle in system settings:
 *
 *  1. [NotificationTypeMapper] + [BleConnectionManager.writeNotification] —
 *     chat/call/sms/email → BLE Notifications characteristic (§3.8).
 *  2. [MapsNotificationExtractor] — Google Maps nav text → BLE Navigation
 *     characteristic (§3.5), best-effort (see that class's doc comment).
 *  3. Its [componentName] is also the enabler component
 *     [com.ridedial.music.MediaSessionMusicBridge] passes to
 *     `MediaSessionManager.getActiveSessions()` — reading active media
 *     sessions requires an enabled `NotificationListenerService`, but not
 *     necessarily a *different* one from notification parsing.
 */
@AndroidEntryPoint
class RideDialNotificationListenerService : NotificationListenerService() {

    @Inject lateinit var bleConnectionManager: BleConnectionManager
    @Inject lateinit var settingsDataStore: SettingsDataStore
    @Inject lateinit var mapsNotificationExtractor: MapsNotificationExtractor
    @Inject lateinit var navigationRelay: NavigationRelay

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Default)

    override fun onListenerConnected() {
        super.onListenerConnected()
        _connected.value = true
    }

    override fun onListenerDisconnected() {
        _connected.value = false
    }

    override fun onDestroy() {
        scope.cancel()
        super.onDestroy()
    }

    override fun onNotificationPosted(sbn: StatusBarNotification) {
        if (sbn.packageName == MapsNotificationExtractor.MAPS_PACKAGE_NAME) {
            mapsNotificationExtractor.extract(sbn)?.let { navState ->
                scope.launch { navigationRelay.pushNavUpdate(navState) }
            }
            return
        }

        val type = NotificationTypeMapper.classify(this, sbn.packageName, sbn.notification) ?: return
        scope.launch {
            val enabledTypes = settingsDataStore.preferences.first().enabledNotificationTypes
            if (type.wire !in enabledTypes) return@launch

            val extras = sbn.notification.extras
            val title = extras?.getCharSequence(Notification.EXTRA_TITLE)?.toString().orEmpty()
            val text = extras?.getCharSequence(Notification.EXTRA_TEXT)?.toString().orEmpty()

            val payload = PhoneNotification(
                type = type.wire,
                title = title,
                // §3.8: for type "call", title is the caller name/number and body is empty.
                body = if (type == NotificationType.CALL) "" else text,
                id = sbn.postTime,
            )
            bleConnectionManager.writeNotification(payload)
        }
    }

    override fun onNotificationRemoved(sbn: StatusBarNotification) {
        if (sbn.packageName == MapsNotificationExtractor.MAPS_PACKAGE_NAME) {
            scope.launch { navigationRelay.clearNav() }
        }
    }

    companion object {
        fun componentName(context: Context): ComponentName = ComponentName(context, RideDialNotificationListenerService::class.java)

        private val _connected = MutableStateFlow(false)

        /** Whether the user has granted notification access and the listener is bound. */
        val connected: StateFlow<Boolean> = _connected.asStateFlow()
    }
}
