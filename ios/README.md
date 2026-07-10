# RideDial — iOS Companion App

SwiftUI + CoreBluetooth companion app for the RideDial smart bicycle
computer. Talks to the ESP32-S3 head unit exactly per
[`../docs/BLE_PROTOCOL.md`](../docs/BLE_PROTOCOL.md), and mirrors the
head unit's dark, accent-colored visual language from
[`../docs/DESIGN_SPEC.md`](../docs/DESIGN_SPEC.md) on four phone screens:
Pairing, Dashboard, Ride History, Settings.

No third-party dependencies — Apple frameworks only (CoreBluetooth,
SwiftData, Combine, UserNotifications, MediaPlayer, CoreLocation, MapKit,
CryptoKit).

## Building

This repo does not contain a hand-authored `.xcodeproj` — that file is
generated deterministically from [`project.yml`](project.yml) via
[XcodeGen](https://github.com/yonaskolb/XcodeGen), which avoids the
notoriously fragile experience of hand-editing/merging a binary-adjacent
`project.pbxproj`.

```sh
brew install xcodegen   # one-time
cd ios
xcodegen generate       # produces RideDial.xcodeproj
open RideDial.xcodeproj
```

Re-run `xcodegen generate` any time `project.yml` or the source file list
changes (new/removed/renamed `.swift` files) — the generated `.xcodeproj`
is a build artifact and is not meant to be hand-edited or committed to
review; treat `project.yml` as the source of truth.

Before archiving for a real device/TestFlight, set `DEVELOPMENT_TEAM` in
`project.yml`'s `settings.base` to your Apple Developer Team ID.

## Deviations from the brief — please read

**Deployment target is iOS 17.0, not iOS 16+.** The brief asked for both
"Target: iOS 16+" and, explicitly and twice
(`docs/ARCHITECTURE.md`'s iOS module layout, and the Data/ feature spec),
SwiftData for ride history persistence. These two requirements are
mutually exclusive: SwiftData is an iOS 17+-only framework — Apple never
backported it to iOS 16. Since SwiftData was the more specific, twice-
stated requirement, this project keeps SwiftData and raises the real
deployment target to 17.0 (`project.yml`'s `options.deploymentTarget` and
each target's `deploymentTarget`). If iOS 16 support is a hard
requirement in practice, the fix is to swap `Data/RideRecord.swift`'s
`@Model` classes for a Core Data model instead (`NSManagedObject` +
`NSPersistentContainer`) — everything else in the app (SwiftUI, Combine,
`ObservableObject`) is iOS 16-compatible as written and does not need to
change.

Per the brief's guidance ("iOS 16+ target means `ObservableObject`/
`@Published` is the safer baseline"), the whole codebase consistently
uses `ObservableObject`/`@Published` rather than the iOS 17-only
`@Observable` macro, even though the deployment target bump would now
technically allow `@Observable`. This was a deliberate consistency choice
to keep one state-management idiom throughout, not an oversight.

**No app icon PNG or bundled custom fonts.** This container has no image-
generation tooling. `RideDial/Resources/Assets.xcassets/AppIcon.appiconset/`
has a valid `Contents.json` (modern single-1024px-source format) but is
missing the actual `AppIcon-1024.png` — add one before archiving; Xcode
will complain but Debug builds to a simulator/device should still work.
Similarly, `RideDial/Resources/Fonts/` is an empty placeholder: the design
spec's typefaces (Barlow Condensed 600/700, Archivo 400–800) aren't
bundled. `Views/Theme/RideDialTypography.swift` calls `Font.custom(...)`
by name, which **silently falls back to the system font** when the named
font isn't installed (not a crash) — so the app renders correctly today,
just with San Francisco standing in for Barlow Condensed/Archivo. Drop the
real `.ttf`/`.otf` files into `RideDial/Resources/Fonts/` and register
their filenames in `RideDial/App/Info.plist`'s `UIAppFonts` array to get a
pixel-exact match with the firmware/Android UI.

## Module layout

Mirrors `docs/ARCHITECTURE.md`'s "iOS module layout" section exactly:

```
RideDial/
├── App/              RideDialApp.swift (@main), RideDialAppDelegate.swift,
│                      Info.plist, RideDial.entitlements
├── BLE/               RideDialBLEManager.swift (CBCentralManager/CBPeripheral),
│                      BLEUUIDs.swift, BLEConnectionState.swift,
│                      Codec/  — one Codable-backed encode/decode file per
│                                BLE_PROTOCOL.md §3.x characteristic
├── Domain/             Shared Codable models matching the BLE JSON 1:1:
│                        DeviceInfo, BatteryStatus, RideSnapshot, MusicState,
│                        NavState, RideDialSettings, WeatherPayload,
│                        NotificationPayload, OTAModels
├── Data/                SwiftData models (RideRecord, RidePointRecord),
│                         RideHistoryRepository, RideLocationRecorder
│                         (CoreLocation route recording), RideSessionController
│                         (bridges live RideSnapshot -> persistence),
│                         SettingsStore (UserDefaults-backed)
├── Weather/              OpenMeteoClient (URLSession, no API key),
│                         WeatherService (periodic fetch -> BLE push)
├── Music/                 MusicBridge (MPMusicPlayerController /
│                          MPRemoteCommandCenter <-> BLE Music Control)
├── Navigation/             NavigationRelay (accept-and-relay API; see below)
├── Notifications/           NotificationRelay + SharedNotificationStore
│                            (App Group mailbox for the Share Extension)
├── OTA/                      OTAManager (download + chunked BLE transfer)
└── Views/                    SwiftUI screens: Pairing, Dashboard,
                               RideHistory (+ detail/map), Settings,
                               Theme/ (color + font tokens), RootView.swift,
                               Components/ (SignalBarsView, StatusDot)

RideDialShareExtension/    Share Extension target — see "Notifications" below.
```

## BLE contract

`BLE/BLEUUIDs.swift` hardcodes the exact service/characteristic UUIDs from
`docs/BLE_PROTOCOL.md` §2 (`8e4000XX-f315-4f60-9fb8-524944454449`). Every
JSON payload in the protocol doc has a matching `Codable` struct in
`Domain/` and a thin encode/decode wrapper in `BLE/Codec/` — field names
and `CodingKeys` are written to match the JSON exactly (e.g.
`RideDialSettings.autoSleepSec`, `RideSnapshot.tripTimeSec`).

- **Pairing** happens automatically: CoreBluetooth has no explicit "pair"
  call. The first read/write/subscribe against an encrypted characteristic
  triggers LE Secure Connections pairing at the OS level ("Just Works,"
  per §7 — the ESP32 has no display for numeric comparison). There is no
  app-level pairing code to write.
- **Auto-reconnect** follows §6: `RideDialBLEManager` tries
  `retrieveConnectedPeripherals` then `retrievePeripherals(withIdentifiers:)`
  using a UUID persisted in `UserDefaults`, falling back to scanning only
  when there's no known device.
- **Background restoration**: the central manager is created with
  `CBCentralManagerOptionRestoreIdentifierKey`, and
  `RideDialAppDelegate` forces `RideDialBLEManager.shared` to exist before
  `application(_:didFinishLaunchingWithOptions:)` returns, so a background
  relaunch can deliver `willRestoreState`.
- **"Forget"** (Pairing screen, long-press a device): iOS has no API for
  an app to unbond a BLE peripheral. The button clears RideDial's own
  cached identifier (stops silent reconnect attempts) and deep-links to
  Settings > Bluetooth via `UIApplication.openSettingsURLString`, where
  the user does the actual unpairing.

## Honest platform-limitation write-ups

Three of the required modules ask for things iOS's sandboxing model does
not allow a third-party app to do generically. Each is implemented as
fully and honestly as the platform permits, documented in-code and here
rather than faked:

**Notifications** (`Notifications/NotificationRelay.swift`) — iOS has no
equivalent of Android's `NotificationListenerService`; a third-party app
cannot read other apps' notification content system-wide. What's real
here: (1) the BLE write path and JSON codec are complete and match
`BLE_PROTOCOL.md` §3.8 exactly, independently testable; (2) a Share
Extension target (`RideDialShareExtension/`) is the best-effort real
mechanism — the user manually shares a notification's text to RideDial
(via whatever "Share" affordance the source app exposes), picks a type,
and it's queued in an App Group `UserDefaults` suite
(`SharedNotificationStore`) for the main app to drain and relay over BLE
next time it's foregrounded. This requires per-item user action; it is
not automatic. (3) This feature is realistically Android-primary — the
Android companion app's `NotificationListenerService` can forward
notifications automatically and generically; iOS users get the manual
Share Extension path as the closest Apple allows.

**Navigation** (`Navigation/NavigationRelay.swift`) — there is no public
API for a third-party app to intercept Apple Maps' or Google Maps' own
turn-by-turn guidance. `NavigationRelay` is a clean accept-and-relay API
(`send(_:)`, `sendTurn(...)`, `clear()`) that a future input source can
call: a first-party RideDial routing engine built on `MKDirections` (which
*does* get full turn-by-turn step data for routes it requests itself), a
future CarPlay navigation scene, or a manual test harness during
development. It is not a live Maps integration today.

**Music** (`Music/MusicBridge.swift`) — `MPMusicPlayerController`/
`MPNowPlayingInfoCenter` reliably cover the built-in Music app only; there
is no public API to read Spotify's/YouTube Music's now-playing state from
an unrelated app. `source` is always reported as `.phone`, never inferred
as a specific third-party app. Incoming `{"type":"command","action":"volume"}`
frames from the device are recorded (`lastRequestedVolume`) but not
silently "applied" — `MPMusicPlayerController.volume`'s setter has been a
documented no-op since iOS 7, and the only sanctioned way to change system
volume (`MPVolumeView`) requires the user to physically drag an on-screen
slider, which no headless API can simulate.

## Concurrency notes

`RideDialBLEManager` is a plain (non-actor-isolated) class: its
`CBCentralManager` is created with `queue: nil`, which Apple documents as
dispatching every delegate callback on the main queue, so `@Published`
mutations happen directly in those callbacks with no `Task`/`MainActor`
ceremony. `WeatherService` and `OTAManager` are also plain classes
(deliberately *not* `@MainActor`, so they can be constructed from
`RideDialApp.init()`, which SwiftUI does not run on the main actor) —
their `async` functions wrap the specific `@Published` mutations that
happen after an `await` in `MainActor.run { }` rather than isolating the
whole type.

## Testing without hardware

- The Pairing screen only lists devices advertising
  `8e400000-f315-4f60-9fb8-524944454449`; a firmware dev board or a BLE
  peripheral simulator (e.g. LightBlue's "virtual peripheral" or a second
  phone running a GATT-server test app) advertising that UUID and serving
  the characteristics in `docs/BLE_PROTOCOL.md` §2 is required to exercise
  the full connect/subscribe/write flow end-to-end.
- `Weather/OpenMeteoClient` and `Music/MusicBridge` can be exercised
  without any BLE connection — point a temporary debug view at
  `WeatherService.refresh()` or play something in Apple Music and watch
  `MusicBridge.nowPlaying` update.
- `NavigationRelay`/`NotificationRelay` are just thin wrappers over
  `RideDialBLEManager.write*` — call them directly from a debug button or
  a unit test target to confirm the JSON on the wire matches
  `docs/BLE_PROTOCOL.md` byte-for-byte.
