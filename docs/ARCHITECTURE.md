# Architecture

## Firmware module layout (`firmware/`)

```
firmware/
├── platformio.ini
├── partitions.csv              # OTA-aware partition table (two app slots)
├── include/
│   └── config.h                # pins, board config, feature flags
├── src/
│   ├── main.cpp                # setup()/loop(): wires modules together, starts FreeRTOS tasks. NOT business logic.
│   ├── display/                 # LCD + touch/rotary/button HAL, LVGL port (flush cb, tick, input driver)
│   ├── ui/
│   │   ├── screens/             # one file per screen: boot, start, dashboard, settings, bluetooth, + subscreens (brightness, units, nav overlay, notification toast)
│   │   ├── widgets/             # reusable LVGL widgets: speed ring, segmented ticks, list row, status chip
│   │   ├── theme/                # color tokens, fonts (generated LVGL C fonts), style helpers — mirrors docs/DESIGN_SPEC.md
│   │   └── ui_manager.{h,cpp}   # screen stack/navigation, transition animations
│   ├── bluetooth/                # NimBLE GATT server: service/characteristic defs (per docs/BLE_PROTOCOL.md), (de)serializers, pairing/bonding, reconnection
│   ├── gps/                      # optional GPS module driver + NMEA parsing (position, speed-from-GPS fallback)
│   ├── sensor/                    # speed sensor (reed/hall), IMU-optional, debouncing, filtering
│   ├── ride/                      # RideManager: state machine (idle/riding/paused), metrics computation (speed/avg/max/distance/time/calories), zone classification
│   ├── storage/                   # LittleFS + Preferences(NVS) wrappers: ride history log, odometer, last-ride cache
│   ├── settings/                  # SettingsManager: brightness/units/theme/accent/sleep timers, persisted via storage/
│   ├── battery/                   # ADC fuel-gauge read, charge detection, low-battery mode, power management (sleep/wake)
│   ├── weather/                   # holds last weather payload pushed from phone, exposes to UI
│   ├── music/                     # now-playing state + command dispatch to BLE music characteristic
│   ├── navigation/                # nav overlay state received from phone
│   ├── ota/                       # OTA control/data characteristic handlers, esp_ota_* wrapper, rollback
│   └── utils/                     # logging macros, JSON helpers (ArduinoJson wrappers), time/format helpers, ring buffer
└── test/                          # native unit tests (PlatformIO `pio test -e native`) for ride metrics, JSON codecs, state machines — no hardware required
```

**Rules:** `main.cpp` only calls `xTaskCreate`/`setup` on manager singletons; no
screen logic, no BLE parsing there. Each module exposes a small header
interface and owns its own state; cross-module communication goes through
typed structs/callbacks (e.g. `RideManager` publishes a `RideSnapshot`
struct that both `ui/screens/dashboard` and `bluetooth` consume), never
global mutable state reached into directly.

**Concurrency:** FreeRTOS tasks — `lvglTask` (UI, pinned core 1, ~16ms
period), `bleTask` (NimBLE host, core 0), `sensorTask` (speed/battery
polling, core 0). Communication via `QueueHandle_t`/`EventGroupHandle_t`;
LVGL calls are only ever made from `lvglTask` (guarded by a mutex if any
other task needs to request a redraw).

## Android module layout (`android/`)

```
android/app/src/main/java/com/ridedial/
├── ble/            GATT client, connection state machine, characteristic codecs (mirrors docs/BLE_PROTOCOL.md), auto-reconnect
├── data/           Room database (ride history), DataStore (settings/prefs), repositories
├── domain/         use-cases / models shared by UI (RideSummary, DeviceInfo, WeatherPayload, ...)
├── weather/         weather API client (mobile internet), maps JSON → BLE Weather payload
├── music/            MediaSession listener bridge (Spotify/Apple/YTM/phone) → BLE Music Control
├── navigation/        turn-by-turn relay: consumes platform nav intents/notifications, maps → BLE Navigation payload
├── notifications/      NotificationListenerService → filters by enabled type → BLE Notifications payload
├── ota/               firmware image download + BLE OTA transfer with progress
└── ui/                Jetpack Compose screens (Pairing, Dashboard, RideHistory, Settings, per-ride detail/map) + navigation graph, Material 3 theme matching docs/DESIGN_SPEC.md tokens
```

## iOS module layout (`ios/`)

```
ios/RideDial/
├── BLE/              CoreBluetooth central manager, characteristic codecs, auto-reconnect, background restoration
├── Data/              SwiftData models (ride history), UserDefaults/AppStorage (settings), repositories
├── Domain/             shared models/use-cases
├── Weather/             weather API client
├── Music/                MPMusicPlayerController / MPNowPlayingInfoCenter bridge
├── Navigation/            turn-by-turn relay (CoreLocation/MapKit or intercepted nav)
├── Notifications/          notification relay (NotificationCenter extension hook)
├── OTA/                    firmware image transfer + progress
└── Views/                  SwiftUI screens (Pairing, Dashboard, RideHistory, Settings, ride detail/map) + RideDialApp entry point, theme matching docs/DESIGN_SPEC.md tokens
```

## Data Flow (high level)

```
Sensors/GPS ──▶ RideManager ──▶ RideSnapshot ──┬──▶ LVGL dashboard screen (60fps anim)
                                                 └──▶ BLE Ride Data characteristic (1Hz notify)
                                                             │
Phone (Weather API) ──▶ BLE Weather write ─────────────────▶ weather/ module ──▶ dashboard status row
Phone (Media session) ──▶ BLE Music Control write ─────────▶ music/ module ────▶ dashboard music row
Phone (Maps/nav) ──▶ BLE Navigation write ─────────────────▶ navigation/ module ▶ nav overlay screen
Phone (NotificationListener) ──▶ BLE Notifications write ──▶ ui/screens toast
Device buttons ──▶ BLE Music Control notify(command) ──────▶ phone media session
Settings screen / mobile Settings UI ──▶ BLE Settings (bidi) ──▶ settings/ + storage/ (NVS) ──▶ persisted, re-notified to all clients
```

See `docs/diagrams.md` for sequence/state diagrams.
