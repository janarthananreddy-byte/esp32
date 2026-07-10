package com.ridedial.navigation

import android.app.Notification
import android.service.notification.StatusBarNotification
import com.ridedial.domain.model.NavState
import com.ridedial.domain.model.NavTurn
import javax.inject.Inject
import javax.inject.Singleton

/**
 * Best-effort extractor for Google Maps' turn-by-turn navigation
 * notification (package `com.google.android.apps.maps`), used as a
 * fallback nav source when the user hasn't wired up a first-party routing
 * screen.
 *
 * IMPORTANT LIMITATION: Android provides no structured turn-by-turn API for
 * third-party apps to read from Google Maps — this works only by regex-
 * matching the notification's title/text strings, which are plain
 * human-readable, locale-dependent copy Google can change at any time
 * without notice (e.g. "800 ft", "0.3 mi", "Turn left onto Baker Street").
 * Treat this as a demo-quality integration, not a contract: it will
 * silently stop extracting fields (falling back to `active = true` with
 * nulls) if Maps changes its notification copy or the device is set to a
 * non-English locale this regex doesn't cover. [NavigationRelay] is the
 * stable, testable seam — prefer wiring a real routing SDK's turn-by-turn
 * callback into it over improving this regex.
 */
@Singleton
class MapsNotificationExtractor @Inject constructor() {

    fun extract(sbn: StatusBarNotification): NavState? {
        if (sbn.packageName != MAPS_PACKAGE_NAME) return null
        val extras = sbn.notification.extras ?: return null
        val title = extras.getCharSequence(Notification.EXTRA_TITLE)?.toString().orEmpty()
        val text = extras.getCharSequence(Notification.EXTRA_TEXT)?.toString().orEmpty()
        val combined = "$title $text".trim()
        if (combined.isBlank()) return null

        // Maps clears/replaces the notification when navigation ends; we can't
        // reliably distinguish "navigation ended" from "any other Maps
        // notification" from content alone, so onNotificationRemoved() in the
        // listener service is what actually triggers clearNav().
        return NavState(
            active = true,
            nextTurn = parseTurn(combined)?.wire,
            distanceM = parseDistanceMeters(combined),
            street = text.takeIf { it.isNotBlank() && !it.equals(title, ignoreCase = true) },
            eta = null,
            etaMinutes = null,
        )
    }

    private fun parseTurn(text: String): NavTurn? {
        val lower = text.lowercase()
        return when {
            lower.contains("arrive") || lower.contains("destination") -> NavTurn.ARRIVE
            lower.contains("u-turn") || lower.contains("u turn") -> NavTurn.UTURN
            lower.contains("slight left") -> NavTurn.SLIGHT_LEFT
            lower.contains("slight right") -> NavTurn.SLIGHT_RIGHT
            lower.contains("turn left") || Regex("""\bleft\b""").containsMatchIn(lower) -> NavTurn.LEFT
            lower.contains("turn right") || Regex("""\bright\b""").containsMatchIn(lower) -> NavTurn.RIGHT
            lower.contains("continue") || lower.contains("straight") || lower.contains("head") -> NavTurn.STRAIGHT
            else -> null
        }
    }

    private fun parseDistanceMeters(text: String): Int? {
        val match = DISTANCE_REGEX.find(text) ?: return null
        val value = match.groupValues[1].toDoubleOrNull() ?: return null
        val unit = match.groupValues[2].lowercase()
        val meters = when (unit) {
            "ft" -> value * 0.3048
            "mi" -> value * 1609.34
            "km" -> value * 1000.0
            "m" -> value
            else -> return null
        }
        return meters.toInt()
    }

    companion object {
        const val MAPS_PACKAGE_NAME = "com.google.android.apps.maps"
        private val DISTANCE_REGEX = Regex("""(\d+(?:\.\d+)?)\s*(ft|mi|km|m)\b""", RegexOption.IGNORE_CASE)
    }
}
