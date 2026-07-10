package com.ridedial.ota

import android.content.Context
import com.ridedial.ble.BleConnectionManager
import com.ridedial.ble.RideDialGattProfile
import com.ridedial.domain.model.OtaBeginRequest
import com.ridedial.domain.model.OtaSimpleAction
import com.ridedial.domain.model.OtaStatus
import dagger.hilt.android.qualifiers.ApplicationContext
import java.io.File
import java.io.IOException
import java.security.MessageDigest
import javax.inject.Inject
import javax.inject.Singleton
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import kotlinx.coroutines.withTimeoutOrNull
import okhttp3.OkHttpClient
import okhttp3.Request

/**
 * Downloads a firmware binary from a configurable URL and streams it to the
 * device over the OTA Control + OTA Data characteristics per
 * BLE_PROTOCOL.md §3.9 / docs/diagrams.md "OTA Sequence", exposing progress
 * as a `StateFlow` the UI observes.
 */
@Singleton
class OtaManager @Inject constructor(
    private val bleConnectionManager: BleConnectionManager,
    private val okHttpClient: OkHttpClient,
    @ApplicationContext private val context: Context,
) {
    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.IO)

    private val _progress = MutableStateFlow<OtaProgress>(OtaProgress.Idle)
    val progress: StateFlow<OtaProgress> = _progress.asStateFlow()

    private var eventsJob: Job? = null

    /** Downloads [firmwareUrl] and pushes it to the device, tagging it as [version]. */
    suspend fun performUpdate(firmwareUrl: String, version: String) = withContext(Dispatchers.IO) {
        _progress.value = OtaProgress.Downloading(0)
        val tempFile = File(context.cacheDir, "ridedial_ota_${version.replace('/', '_')}.bin")
        try {
            val sha256Hex = downloadToFile(firmwareUrl, tempFile) { percent ->
                _progress.value = OtaProgress.Downloading(percent)
            }
            val sizeBytes = tempFile.length()

            val resultDeferred = CompletableDeferred<Unit>()
            eventsJob = scope.launch {
                bleConnectionManager.otaEvents.collect { event ->
                    when (OtaStatus.fromWire(event.status)) {
                        OtaStatus.RECEIVING -> event.progressPct?.let { _progress.value = OtaProgress.Sending(it) }
                        OtaStatus.VERIFYING -> _progress.value = OtaProgress.Verifying
                        OtaStatus.SUCCESS -> {
                            _progress.value = OtaProgress.Success(event.version ?: version)
                            resultDeferred.complete(Unit)
                        }
                        OtaStatus.ERROR -> {
                            _progress.value = OtaProgress.Error(event.code ?: "unknown_error")
                            resultDeferred.complete(Unit)
                        }
                        null -> Unit
                    }
                }
            }

            val began = bleConnectionManager.writeOtaBegin(
                OtaBeginRequest(sizeBytes = sizeBytes, sha256 = sha256Hex, version = version),
            )
            if (!began) {
                _progress.value = OtaProgress.Error("begin_write_failed")
                return@withContext
            }

            streamChunks(tempFile)

            // Firmware verifies SHA-256 and reports verifying/success/error async;
            // give it a generous window to finish flashing + verifying.
            withTimeoutOrNull(OTA_RESULT_TIMEOUT_MS) { resultDeferred.await() }
                ?: run { _progress.value = OtaProgress.Error("timed_out_waiting_for_device") }
        } catch (e: IOException) {
            _progress.value = OtaProgress.Error(e.message ?: "download_failed")
        } finally {
            eventsJob?.cancel()
            tempFile.delete()
        }
    }

    /** Sent after the device reports `{"status":"success",...}` to make the new image boot-active. */
    suspend fun commit(): Boolean = bleConnectionManager.writeOtaAction(OtaSimpleAction.commit())

    suspend fun abort(): Boolean {
        val ok = bleConnectionManager.writeOtaAction(OtaSimpleAction.abort())
        _progress.value = OtaProgress.Idle
        return ok
    }

    private fun downloadToFile(url: String, target: File, onProgress: (Int) -> Unit): String {
        val request = Request.Builder().url(url).build()
        okHttpClient.newCall(request).execute().use { response ->
            if (!response.isSuccessful) throw IOException("HTTP ${response.code} downloading $url")
            val body = response.body ?: throw IOException("Empty OTA response body")
            val totalBytes = body.contentLength()
            val digest = MessageDigest.getInstance("SHA-256")
            var bytesRead = 0L
            target.outputStream().use { out ->
                body.byteStream().use { input ->
                    val buffer = ByteArray(DOWNLOAD_BUFFER_SIZE)
                    while (true) {
                        val read = input.read(buffer)
                        if (read == -1) break
                        out.write(buffer, 0, read)
                        digest.update(buffer, 0, read)
                        bytesRead += read
                        if (totalBytes > 0) {
                            onProgress(((bytesRead * 100) / totalBytes).toInt().coerceIn(0, 100))
                        }
                    }
                }
            }
            return digest.digest().joinToString("") { "%02x".format(it) }
        }
    }

    private suspend fun streamChunks(file: File) {
        val chunkSize = RideDialGattProfile.REQUESTED_MTU - 3
        val totalBytes = file.length()
        var sent = 0L
        file.inputStream().use { input ->
            val buffer = ByteArray(chunkSize)
            while (true) {
                val read = input.read(buffer)
                if (read == -1) break
                val chunk = if (read == buffer.size) buffer else buffer.copyOf(read)
                bleConnectionManager.writeOtaDataChunk(chunk)
                sent += read
                if (totalBytes > 0) {
                    _progress.value = OtaProgress.Sending(((sent * 100) / totalBytes).toInt().coerceIn(0, 100))
                }
            }
        }
    }

    companion object {
        private const val DOWNLOAD_BUFFER_SIZE = 8192
        private const val OTA_RESULT_TIMEOUT_MS = 120_000L
    }
}
