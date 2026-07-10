package com.ridedial.ble.codec

import com.ridedial.domain.model.BatteryStatus
import com.ridedial.domain.model.MusicMessage
import com.ridedial.domain.model.MusicNowPlaying
import com.ridedial.domain.model.NavState
import com.ridedial.domain.model.NotificationType
import com.ridedial.domain.model.OtaBeginRequest
import com.ridedial.domain.model.PhoneNotification
import com.ridedial.domain.model.RideDialSettings
import com.ridedial.domain.model.RideState
import com.ridedial.domain.model.WeatherPayload
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

/**
 * Verifies every BLE_PROTOCOL.md payload shape decodes/encodes exactly as
 * documented, using the literal example JSON from the spec where possible.
 * Pure-JVM test: the codecs under test have no Android framework
 * dependency, so this runs under `./gradlew test` without a device/emulator
 * or the Android SDK.
 */
class CodecRoundTripTest {

    @Test
    fun `battery decode matches spec example`() {
        val json = """{ "level": 82, "charging": false, "voltageMv": 3980, "lowBattery": false }"""
        val battery = BatteryCodec.decode(json.toByteArray())
        assertEquals(BatteryStatus(level = 82, charging = false, voltageMv = 3980, lowBattery = false), battery)
    }

    @Test
    fun `ride data decode matches full spec example and unknown state maps to UNKNOWN`() {
        val json = """
            {
              "state": "riding", "speed": 22.4, "avgSpeed": 19.8, "maxSpeed": 31.2,
              "distance": 15.3, "distanceRemaining": 2.4, "tripTimeSec": 4521,
              "movingTimeSec": 4110, "segmentElapsedSec": 92, "calories": 412,
              "cadence": null, "heartRate": null, "elevationM": null,
              "battery": 82, "temperature": 29, "weather": "sunny",
              "music": "Believer", "artist": "Imagine Dragons", "units": "metric",
              "lastKmCrossed": 15, "timestamp": 1735500000
            }
        """.trimIndent()
        val snapshot = RideDataCodec.decode(json.toByteArray())
        requireNotNull(snapshot)
        assertEquals(22.4, snapshot.speed)
        assertEquals(RideState.RIDING, snapshot.rideState)
        assertNull(snapshot.cadence)
        assertEquals("Imagine Dragons", snapshot.artist)

        val unknownState = RideDataCodec.decode("""{"state":"bogus"}""".toByteArray())
        assertEquals(RideState.UNKNOWN, unknownState?.rideState)
    }

    @Test
    fun `missing fields decode as null, not zero, per protocol section 5`() {
        val snapshot = RideDataCodec.decode("""{"speed": 12.0}""".toByteArray())
        requireNotNull(snapshot)
        assertEquals(12.0, snapshot.speed)
        assertNull(snapshot.distance)
        assertNull(snapshot.calories)
    }

    @Test
    fun `settings partial write omits null fields`() {
        val bytes = SettingsCodec.encode(RideDialSettings(brightness = 55))
        val json = bytes.toString(Charsets.UTF_8)
        assertTrue("expected only brightness key, got: $json", json == """{"brightness":55}""")
    }

    @Test
    fun `settings full decode round trips`() {
        val json = """
            {"theme":"dark","brightness":80,"units":"metric","clockFormat":"24h",
             "autoSleepSec":30,"screenTimeoutSec":60,"accentColor":"#4cc38a",
             "nightMode":"auto","bluetoothEnabled":true}
        """.trimIndent()
        val settings = SettingsCodec.decode(json.toByteArray())
        assertEquals(
            RideDialSettings("dark", 80, "metric", "24h", 30, 60, "#4cc38a", "auto", true),
            settings,
        )
    }

    @Test
    fun `weather encode matches spec shape`() {
        val bytes = WeatherCodec.encode(WeatherPayload(temperature = 18, condition = "sunny", icon = "sun", humidity = 55, windKph = 12.0))
        val json = bytes.toString(Charsets.UTF_8)
        assertTrue(json.contains(""""temperature":18"""))
        assertTrue(json.contains(""""condition":"sunny""""))
    }

    @Test
    fun `music control discriminates nowPlaying vs command by type field`() {
        val nowPlayingJson = """{"type":"nowPlaying","track":"Believer","artist":"Imagine Dragons","album":"Evolve","isPlaying":true,"volume":70,"source":"spotify"}"""
        val commandJson = """{"type":"command","action":"pause"}"""

        val nowPlaying = MusicControlCodec.decode(nowPlayingJson.toByteArray())
        assertTrue(nowPlaying is MusicMessage.NowPlaying)
        assertEquals("Believer", (nowPlaying as MusicMessage.NowPlaying).payload.track)

        val command = MusicControlCodec.decode(commandJson.toByteArray())
        assertTrue(command is MusicMessage.Command)
        assertEquals("pause", (command as MusicMessage.Command).payload.action)
    }

    @Test
    fun `music now playing encode round trips through decode`() {
        val state = MusicNowPlaying(track = "Song", artist = "Artist", isPlaying = true, volume = 42, source = "phone")
        val bytes = MusicControlCodec.encodeNowPlaying(state)
        val decoded = MusicControlCodec.decode(bytes)
        assertTrue(decoded is MusicMessage.NowPlaying)
        assertEquals(state, (decoded as MusicMessage.NowPlaying).payload)
    }

    @Test
    fun `navigation clear sends active false only`() {
        val bytes = NavigationCodec.encode(NavState.cleared())
        assertEquals("""{"active":false}""", bytes.toString(Charsets.UTF_8))
    }

    @Test
    fun `notification call type carries empty body per spec`() {
        val notification = PhoneNotification(type = NotificationType.CALL.wire, title = "+1 555 0100", id = 42)
        val bytes = NotificationCodec.encode(notification)
        val json = bytes.toString(Charsets.UTF_8)
        assertTrue(json.contains(""""type":"call""""))
        // body must be present as "" on the wire, not omitted (see PhoneNotification.body doc comment).
        assertTrue(json.contains(""""body":"""""))
    }

    @Test
    fun `ota begin request encodes action field`() {
        val bytes = OtaControlCodec.encodeBegin(OtaBeginRequest(sizeBytes = 1_048_576, sha256 = "deadbeef", version = "1.3.0"))
        val json = bytes.toString(Charsets.UTF_8)
        assertTrue(json.contains(""""action":"begin""""))
        assertTrue(json.contains(""""sizeBytes":1048576"""))
    }

    @Test
    fun `ota event decodes status frames`() {
        val event = OtaControlCodec.decodeEvent("""{"status":"receiving","progressPct":42}""".toByteArray())
        assertEquals("receiving", event?.status)
        assertEquals(42, event?.progressPct)
    }
}
