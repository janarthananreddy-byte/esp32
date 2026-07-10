package com.ridedial.ble

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import androidx.core.app.ActivityCompat
import androidx.core.app.NotificationCompat
import androidx.core.content.ContextCompat
import androidx.lifecycle.LifecycleService
import androidx.lifecycle.lifecycleScope
import com.ridedial.R
import com.ridedial.music.MediaSessionMusicBridge
import com.ridedial.weather.WeatherSyncManager
import dagger.hilt.android.AndroidEntryPoint
import javax.inject.Inject
import kotlinx.coroutines.launch

/**
 * Foreground service (type `connectedDevice`, see AndroidManifest.xml) that
 * keeps [BleConnectionManager]'s GATT connection alive while the app is
 * backgrounded, and drives the always-on companions that only matter while
 * connected: pushing weather on a timer and relaying the phone's active
 * media session. Started once a device is connected or a bonded
 * last-known device exists; stopped from the Pairing screen on "Forget".
 */
@AndroidEntryPoint
class RideDialBleService : LifecycleService() {

    @Inject lateinit var bleConnectionManager: BleConnectionManager
    @Inject lateinit var weatherSyncManager: WeatherSyncManager
    @Inject lateinit var musicBridge: MediaSessionMusicBridge

    override fun onCreate() {
        super.onCreate()
        createNotificationChannel()
        startForeground(NOTIFICATION_ID, buildNotification(ConnectionState.Idle))

        lifecycleScope.launch {
            bleConnectionManager.connectionState.collect { state ->
                postNotification(buildNotification(state))
                when (state) {
                    is ConnectionState.Connected -> {
                        weatherSyncManager.start()
                        musicBridge.start()
                    }
                    is ConnectionState.Disconnected -> {
                        weatherSyncManager.stop()
                        if (!state.willAutoReconnect) musicBridge.stop()
                    }
                    else -> Unit
                }
            }
        }
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        super.onStartCommand(intent, flags, startId)
        return START_STICKY
    }

    override fun onDestroy() {
        weatherSyncManager.stop()
        musicBridge.stop()
        super.onDestroy()
    }

    private fun createNotificationChannel() {
        val channel = NotificationChannel(
            CHANNEL_ID,
            getString(R.string.notification_channel_ble_name),
            NotificationManager.IMPORTANCE_MIN,
        )
        getSystemService(NotificationManager::class.java)?.createNotificationChannel(channel)
    }

    private fun buildNotification(state: ConnectionState): Notification {
        val text = when (state) {
            is ConnectionState.Connected -> "Connected to ${state.name ?: state.address}"
            is ConnectionState.Connecting -> "Connecting…"
            is ConnectionState.Bonding -> "Pairing…"
            is ConnectionState.DiscoveringServices -> "Connecting…"
            is ConnectionState.Scanning -> "Scanning for RideDial…"
            is ConnectionState.Disconnected -> if (state.willAutoReconnect) "Reconnecting…" else "Disconnected"
            is ConnectionState.Failed -> "Connection error"
            ConnectionState.Idle -> "Idle"
        }
        return NotificationCompat.Builder(this, CHANNEL_ID)
            .setContentTitle("RideDial")
            .setContentText(text)
            .setSmallIcon(android.R.drawable.stat_sys_data_bluetooth)
            .setOngoing(true)
            .setPriority(NotificationCompat.PRIORITY_MIN)
            .build()
    }

    private fun postNotification(notification: Notification) {
        if (ActivityCompat.checkSelfPermission(this, android.Manifest.permission.POST_NOTIFICATIONS) !=
            PackageManager.PERMISSION_GRANTED && android.os.Build.VERSION.SDK_INT >= 33
        ) {
            return
        }
        ContextCompat.getSystemService(this, NotificationManager::class.java)
            ?.notify(NOTIFICATION_ID, notification)
    }

    companion object {
        private const val NOTIFICATION_ID = 42
        private const val CHANNEL_ID = "ridedial_ble_connection"

        fun start(context: Context) {
            ContextCompat.startForegroundService(context, Intent(context, RideDialBleService::class.java))
        }

        fun stop(context: Context) {
            context.stopService(Intent(context, RideDialBleService::class.java))
        }
    }
}
