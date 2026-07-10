package com.ridedial.data.location

import android.Manifest
import android.content.Context
import android.content.pm.PackageManager
import android.location.Location
import android.location.LocationListener
import android.location.LocationManager
import android.os.Looper
import androidx.core.content.ContextCompat
import dagger.hilt.android.qualifiers.ApplicationContext
import javax.inject.Inject
import javax.inject.Singleton
import kotlinx.coroutines.channels.awaitClose
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.callbackFlow

data class LocationSample(val lat: Double, val lng: Double, val timestampMs: Long)

/**
 * Records phone-GPS samples during a ride for the Ride History route map
 * (ARCHITECTURE.md: "the app can record via phone GPS during a ride as a
 * reasonable default" since firmware doesn't emit GPS over BLE yet). Uses
 * the platform `LocationManager` directly rather than Play Services
 * Fused Location, keeping the dependency surface minimal and the app
 * buildable without Google Play services / API keys.
 */
@Singleton
class RideLocationTracker @Inject constructor(
    @ApplicationContext private val context: Context,
) {
    private val locationManager: LocationManager? =
        context.getSystemService(Context.LOCATION_SERVICE) as? LocationManager

    private fun hasLocationPermission(): Boolean =
        ContextCompat.checkSelfPermission(context, Manifest.permission.ACCESS_FINE_LOCATION) ==
            PackageManager.PERMISSION_GRANTED ||
            ContextCompat.checkSelfPermission(context, Manifest.permission.ACCESS_COARSE_LOCATION) ==
            PackageManager.PERMISSION_GRANTED

    /** Emits a [LocationSample] roughly every [minIntervalMs]/[minDistanceM], whichever comes first. */
    fun locationUpdates(minIntervalMs: Long = 3_000L, minDistanceM: Float = 5f): Flow<LocationSample> = callbackFlow {
        val manager = locationManager
        if (manager == null || !hasLocationPermission()) {
            close()
            return@callbackFlow
        }
        val provider = when {
            manager.isProviderEnabled(LocationManager.GPS_PROVIDER) -> LocationManager.GPS_PROVIDER
            manager.isProviderEnabled(LocationManager.NETWORK_PROVIDER) -> LocationManager.NETWORK_PROVIDER
            else -> null
        }
        if (provider == null) {
            close()
            return@callbackFlow
        }
        val listener = LocationListener { location: Location ->
            trySend(LocationSample(location.latitude, location.longitude, System.currentTimeMillis()))
        }
        manager.requestLocationUpdates(provider, minIntervalMs, minDistanceM, listener, Looper.getMainLooper())
        awaitClose { manager.removeUpdates(listener) }
    }

    /** Best-effort last fix, used to seed the Weather API query — see [com.ridedial.weather.WeatherRepository]. */
    fun lastKnownLocation(): LocationSample? {
        val manager = locationManager ?: return null
        if (!hasLocationPermission()) return null
        val providers = listOf(LocationManager.GPS_PROVIDER, LocationManager.NETWORK_PROVIDER, LocationManager.PASSIVE_PROVIDER)
        val best = providers
            .mapNotNull { provider ->
                try { manager.getLastKnownLocation(provider) } catch (e: SecurityException) { null }
            }
            .maxByOrNull { it.time }
            ?: return null
        return LocationSample(best.latitude, best.longitude, best.time)
    }
}
