package com.ridedial.music

import android.content.Context
import android.media.MediaMetadata
import android.media.VolumeProvider
import android.media.session.MediaController
import android.media.session.MediaSessionManager
import android.media.session.PlaybackState
import android.util.Log
import com.ridedial.ble.BleConnectionManager
import com.ridedial.domain.model.MusicAction
import com.ridedial.domain.model.MusicCommand
import com.ridedial.domain.model.MusicNowPlaying
import com.ridedial.domain.model.MusicSource
import com.ridedial.notifications.RideDialNotificationListenerService
import dagger.hilt.android.qualifiers.ApplicationContext
import javax.inject.Inject
import javax.inject.Singleton
import kotlin.math.roundToInt
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.launch

/**
 * Bridges the phone's active [MediaController] (Spotify, YouTube Music, the
 * phone's default player — anything that publishes a `MediaSession`; Apple
 * Music has no Android client so it's not reachable here) to the BLE Music
 * Control characteristic (§3.4):
 *  - phone → device: relays now-playing metadata whenever it changes.
 *  - device → phone: dispatches `{"type":"command"}` notifies from the
 *    device's buttons to the active session's `MediaController.TransportControls`.
 *
 * `MediaSessionManager.getActiveSessions()` requires an *enabled*
 * `NotificationListenerService` component belonging to this app; it does
 * not need to be the same service that also parses notification content,
 * but we reuse [RideDialNotificationListenerService]'s component as the
 * enabler so the user only has to grant one "Notification access" toggle.
 */
@Singleton
class MediaSessionMusicBridge @Inject constructor(
    @ApplicationContext private val context: Context,
    private val bleConnectionManager: BleConnectionManager,
) {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private val mediaSessionManager: MediaSessionManager? =
        context.getSystemService(Context.MEDIA_SESSION_SERVICE) as? MediaSessionManager

    private var activeController: MediaController? = null
    private var commandJob: Job? = null
    private var started = false

    private val controllerCallback = object : MediaController.Callback() {
        override fun onMetadataChanged(metadata: MediaMetadata?) = pushNowPlaying()
        override fun onPlaybackStateChanged(state: PlaybackState?) = pushNowPlaying()
        override fun onSessionDestroyed() {
            attachController(pickBestController(currentActiveSessions()))
        }
    }

    private val sessionsChangedListener = MediaSessionManager.OnActiveSessionsChangedListener { controllers ->
        attachController(pickBestController(controllers.orEmpty()))
    }

    fun start() {
        if (started) return
        started = true
        val manager = mediaSessionManager
        val componentName = RideDialNotificationListenerService.componentName(context)
        if (manager != null) {
            try {
                manager.addOnActiveSessionsChangedListener(sessionsChangedListener, componentName)
                attachController(pickBestController(currentActiveSessions()))
            } catch (e: SecurityException) {
                Log.w(TAG, "Notification access not granted; music bridge disabled until granted", e)
            }
        }
        commandJob = scope.launch {
            bleConnectionManager.musicCommands.collect { command -> handleDeviceCommand(command) }
        }
    }

    fun stop() {
        if (!started) return
        started = false
        try {
            mediaSessionManager?.removeOnActiveSessionsChangedListener(sessionsChangedListener)
        } catch (e: SecurityException) {
            // Access may already have been revoked; nothing to clean up.
        }
        activeController?.unregisterCallback(controllerCallback)
        activeController = null
        commandJob?.cancel()
        commandJob = null
    }

    private fun currentActiveSessions(): List<MediaController> = try {
        mediaSessionManager?.getActiveSessions(RideDialNotificationListenerService.componentName(context)).orEmpty()
    } catch (e: SecurityException) {
        emptyList()
    }

    private fun pickBestController(controllers: List<MediaController>): MediaController? =
        controllers.firstOrNull { it.playbackState?.state == PlaybackState.STATE_PLAYING } ?: controllers.firstOrNull()

    private fun attachController(controller: MediaController?) {
        if (controller?.sessionToken == activeController?.sessionToken) return
        activeController?.unregisterCallback(controllerCallback)
        activeController = controller
        controller?.registerCallback(controllerCallback)
        pushNowPlaying()
    }

    private fun pushNowPlaying() {
        val controller = activeController
        val payload = if (controller == null) {
            MusicNowPlaying(isPlaying = false)
        } else {
            val metadata = controller.metadata
            val playbackState = controller.playbackState
            MusicNowPlaying(
                track = metadata?.getString(MediaMetadata.METADATA_KEY_TITLE),
                artist = metadata?.getString(MediaMetadata.METADATA_KEY_ARTIST),
                album = metadata?.getString(MediaMetadata.METADATA_KEY_ALBUM),
                isPlaying = playbackState?.state == PlaybackState.STATE_PLAYING,
                volume = currentVolumePercent(controller),
                source = MusicSource.fromPackageName(controller.packageName).wire,
            )
        }
        scope.launch { bleConnectionManager.writeMusicNowPlaying(payload) }
    }

    private fun currentVolumePercent(controller: MediaController): Int? {
        val info = controller.playbackInfo ?: return null
        if (info.maxVolume <= 0) return null
        return ((info.currentVolume.toDouble() / info.maxVolume) * 100).roundToInt()
    }

    private fun handleDeviceCommand(command: MusicCommand) {
        val controller = activeController ?: return
        when (MusicAction.fromWire(command.action)) {
            MusicAction.PLAY -> controller.transportControls.play()
            MusicAction.PAUSE -> controller.transportControls.pause()
            MusicAction.NEXT -> controller.transportControls.skipToNext()
            MusicAction.PREVIOUS -> controller.transportControls.skipToPrevious()
            MusicAction.VOLUME -> command.value?.let { setVolumePercent(controller, it) }
            null -> Log.w(TAG, "Unknown music command action: ${command.action}")
        }
    }

    private fun setVolumePercent(controller: MediaController, percent: Int) {
        val info = controller.playbackInfo ?: return
        if (info.volumeControl == VolumeProvider.VOLUME_CONTROL_FIXED) return
        val target = ((percent.coerceIn(0, 100) / 100.0) * info.maxVolume).roundToInt()
        controller.setVolumeTo(target, 0)
    }

    companion object {
        private const val TAG = "MediaSessionMusicBridge"
    }
}
