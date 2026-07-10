# RideDial — Android Companion App

Kotlin + Jetpack Compose (Material 3) companion app for the RideDial ESP32
bicycle computer. Talks to the device exclusively over the BLE GATT profile
defined in [`docs/BLE_PROTOCOL.md`](../docs/BLE_PROTOCOL.md) — that file
(plus [`docs/DESIGN_SPEC.md`](../docs/DESIGN_SPEC.md) and
[`docs/ARCHITECTURE.md`](../docs/ARCHITECTURE.md)) is the source of truth;
read those first if something here looks off.

## Requirements

Android Studio (Koala+) or JDK 17 + an installed Android SDK
(`compileSdk`/`targetSdk` 34, `minSdk` 26). This container has no SDK
installed, so `./gradlew assembleDebug` will fail on a missing
`android.jar` — that's expected. Open the project in Android Studio (which
will prompt to install the SDK) to actually build/run it.

```bash
cd android
./gradlew assembleDebug          # build debug APK
./gradlew installDebug           # install on a connected device/emulator
./gradlew test                   # JVM unit tests (codec round-trips — no SDK needed)
./gradlew connectedAndroidTest   # instrumented tests (needs a device/emulator)
```

## Module layout

Follows `docs/ARCHITECTURE.md` § "Android module layout" under
`app/src/main/java/com/ridedial/`:

- **`ble/`** — `BleConnectionManager`: the entire GATT client (scan →
  connect → MTU(247) → bond → discover → subscribe), implemented as a
  state machine (`ConnectionState` sealed interface) exposed via
  `StateFlow`. No `BluetoothGattCallback` leaks past this class — every
  async GATT op (`discoverServices`, `requestMtu`, characteristic
  read/write, descriptor write, `readRemoteRssi`) is wrapped with
  `suspendCancellableCoroutine` and serialized through one `Mutex`
  (Android's BLE stack silently drops overlapping requests). Auto-reconnect
  uses `connectGatt(autoConnect = true)` against the last-bonded address
  (§6). `RideDialGattProfile` holds the exact UUIDs from §2.
  `RideDialBleService` is a foreground service (`connectedDevice` type)
  that keeps the connection + weather timer + music bridge alive while
  backgrounded.
  - **`ble/codec/`** — one file per characteristic, all built on
    **kotlinx.serialization** (`Json` configured with
    `ignoreUnknownKeys = true`, `encodeDefaults = false`,
    `explicitNulls = false` — see `RideDialJson.kt`'s doc comment for why).
    Music Control and OTA Control share one characteristic each but carry
    two JSON shapes discriminated by a `type`/`status`/`action` field; those
    codecs peek at the raw `JsonObject` rather than using
    kotlinx-polymorphic serialization, since the two characteristics use
    different discriminator keys and this project uses one shared `Json`
    config everywhere.
- **`data/`** — `data/local/` is Room (`RideEntity` + `RidePointEntity` +
  `RideDao`, one-to-many for the route map); `data/prefs/` is DataStore
  Preferences for phone-local settings (theme, accent, last device address,
  per-type notification toggles, weather cadence, OTA manifest URL) via
  `SettingsDataStore`; `data/repository/` (`DeviceRepository`,
  `SettingsRepository`, `RideHistoryRepository`) is the façade the UI layer
  actually talks to; `data/location/RideLocationTracker` wraps the platform
  `LocationManager` (not Play Services Fused Location — see "Deviations"
  below) to record GPS samples during a ride.
- **`domain/`** — `domain/model/` are the wire-format data classes (1:1
  with the JSON in BLE_PROTOCOL.md §3), and `domain/usecase/` are the
  single-purpose operations named in the task brief
  (`ConnectDeviceUseCase`, `StartRideUseCase`, `StopRideUseCase`,
  `PushWeatherToDeviceUseCase`, `ForgetDeviceUseCase`).
- **`weather/`** — Retrofit + OkHttp client for Open-Meteo
  (`https://api.open-meteo.com/v1/forecast`, no API key), `WeatherCodeMapper`
  (WMO code → `sunny|cloudy|rainy` per §3.7), `WeatherSyncManager` (periodic
  push while connected, interval configurable from Settings).
- **`music/`** — `MediaSessionMusicBridge`: reads the phone's active
  `MediaController` (Spotify, YouTube Music, the default player — anything
  publishing a `MediaSession`; there's no Apple Music client on Android) and
  relays now-playing state to BLE; dispatches device `{"type":"command"}`
  notifies to the controller's `TransportControls`.
- **`navigation/`** — `NavigationRelay` is the stable, directly-testable
  interface (`pushNavUpdate`/`clearNav`) that anything can call.
  `MapsNotificationExtractor` is one caller: a best-effort regex parser of
  Google Maps' navigation notification text. **This is explicitly not a
  reliable integration** — see the doc comment on that class for why
  (no structured turn-by-turn API exists for third-party Android apps to
  read from Maps; it's scraping human-readable, localizable notification
  copy that can change without notice).
- **`notifications/`** — `RideDialNotificationListenerService` is the
  app's *single* `NotificationListenerService` (see its doc comment for why
  it also serves as the music bridge's session-access enabler and hosts the
  Maps nav extraction call — one "Notification access" grant instead of
  three). Filters by package name / `Notification.category`, maps to
  BLE_PROTOCOL.md §3.8's `type` enum, checks the DataStore per-type toggle,
  writes to BLE.
- **`ota/`** — `OtaManager`: downloads a firmware binary from a
  configurable URL (OkHttp streaming, SHA-256 computed while writing to a
  cache file), then plays out the §3.9 handshake (`begin` → chunked OTA
  Data writes at `MTU-3` bytes → wait for `verifying`/`success`/`error` →
  `commit`), exposing `StateFlow<OtaProgress>`.
- **`ui/`** — Compose/Material 3. `ui/theme/` maps DESIGN_SPEC.md's color
  tokens onto a dark `ColorScheme` (`RideDialColors` keeps the spec's token
  names so the two UIs stay traceable). `ui/components/` has the shared
  widgets: `SpeedRing` (Canvas-drawn, same 200°-sweep segmented-tick
  geometry and `startAngle=170°` as the on-device ring, animated with
  `animateFloatAsState`/`animateColorAsState`), `RoutePolyline` (Canvas
  equirectangular-fit polyline for the ride detail map — deliberately not
  the Google Maps SDK, see "Deviations"), `RssiBars`, `StatusDot`,
  `RideDialListRow` (the shared card-row style used by Pairing/Settings/
  History), `WeatherIcon`. Four screens (`ui/pairing`, `ui/dashboard`,
  `ui/history`, `ui/settings`) each with a Hilt `ViewModel`, wired into a
  bottom-nav `NavHost` in `ui/RideDialApp.kt`.
- **`di/`** — Hilt modules (`NetworkModule`, `DatabaseModule`,
  `BindingsModule`). Not listed in ARCHITECTURE.md's package table but a
  reasonable, conventional addition for DI wiring — everything else follows
  the spec's layout exactly.

## Key decisions

- **BLE**: native `BluetoothGatt`/`BluetoothLeScanner` only, per the task
  brief — no Nordic/other BLE library. (Note: the top-level repo
  `README.md` lists "Nordic BLE" for the Android stack; this build
  deliberately does not use it, per this task's explicit instruction to
  keep dependencies minimal and avoid licensing/availability risk. Flagging
  this discrepancy for whoever reconciles the two docs.)
- **Serialization**: kotlinx.serialization everywhere (BLE payloads,
  Retrofit's Open-Meteo client via `retrofit2-kotlinx-serialization-converter`).
  One format, one `Json` config for the BLE codecs.
- **Networking**: Retrofit + OkHttp for Open-Meteo (and available for a
  future OTA manifest fetch); OkHttp alone (streaming) for the OTA binary
  download itself.
- **DI**: Hilt. Not in ARCHITECTURE.md's package list but standard for a
  project this size with this many singletons (`BleConnectionManager`,
  repositories, sync managers) shared across Activities/ViewModels/Services.
- **GPS recording**: platform `LocationManager` directly, not Play Services
  Fused Location — keeps the app buildable with zero Google Play
  services/API-key dependency, consistent with the "no Google Maps SDK for
  the ride-detail map" choice.
- **Ride-detail map**: a from-scratch Canvas polyline
  (`ui/components/RoutePolyline.kt`) instead of the Google Maps SDK, per
  ARCHITECTURE.md's explicit guidance to keep this buildable without
  secrets.
- **Fonts**: DESIGN_SPEC.md specifies Barlow Condensed / Archivo, which ship
  as LVGL-converted `.ttf`s under `firmware/`, not as Android font
  resources. `ui/theme/Type.kt` uses `FontFamily.SansSerif`/`Default` at the
  same weights/sizes as a placeholder — drop the real `.ttf` files into
  `app/src/main/res/font/` and swap the two `FontFamily` values in that file
  to pixel-match the on-device typography.
- **Launcher icon**: a simple vector adaptive icon echoing the boot-screen
  ring motif (`res/drawable/ic_launcher_foreground.xml`), no bitmap assets.

## Deviations / things to flag for review

1. **"Reset device" (Settings screen)**: BLE_PROTOCOL.md has no dedicated
   factory-reset opcode on any characteristic as of v1.0. `SettingsRepository.resetDeviceToDefaults()`
   writes the Settings characteristic back to firmware defaults (which
   `settings/SettingsManager` on the firmware side persists like any other
   write) — this is "reset settings to defaults," not a true device
   wipe/reboot. If firmware later adds a real reset opcode, wire it into
   that function.
2. **Maps navigation extraction is best-effort by design** (see
   `navigation/MapsNotificationExtractor.kt`'s doc comment) — it's a
   fallback data source, not a contract. `NavigationRelay` is the stable
   seam; prefer wiring a real routing SDK's turn-by-turn callback into it.
3. **Weather fallback location**: `WeatherRepository` falls back to a
   hardcoded San Francisco coordinate when the phone has no GPS fix yet
   (first launch, permission denied, indoors) so the periodic BLE push
   still has *something* to send rather than skipping the tick — clearly
   commented at the call site.
4. Root-level `README.md` says "Nordic BLE" for Android; this module uses
   the native Android BLE APIs per this task's explicit instructions (see
   "Key decisions" above). Worth reconciling the two docs.

## Not yet wired (explicitly out of scope here, tracked for later)

- Real Barlow Condensed / Archivo font assets (see "Fonts" above).
- A first-party turn-by-turn routing screen to replace the Maps-notification
  fallback.
- OTA manifest auto-discovery (currently a manually-entered URL + version in
  Settings, per `OtaManager`'s `performUpdate(firmwareUrl, version)` signature).
