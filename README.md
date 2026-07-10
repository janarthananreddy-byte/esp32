# RideDial

A commercial-grade smart bicycle computer ecosystem: an ESP32-S3 head unit
with a 1.47" round 412×412 display running LVGL v9, paired over Bluetooth
Low Energy with native Android (Kotlin/Compose) and iOS (SwiftUI) companion
apps.

## Repository Layout

```
esp32/
├── firmware/     ESP32-S3 firmware (PlatformIO, Arduino framework, LVGL v9)
├── android/      Android companion app (Kotlin, Jetpack Compose)
├── ios/          iOS companion app (SwiftUI, CoreBluetooth)
├── design/       Original design handoff (HTML reference, not shipped)
└── docs/         Shared specs: BLE protocol, architecture, diagrams, build guide
```

## Start Here

- [`docs/BLE_PROTOCOL.md`](docs/BLE_PROTOCOL.md) — the GATT contract shared by all three codebases. Read this first if you're touching any BLE code.
- [`docs/DESIGN_SPEC.md`](docs/DESIGN_SPEC.md) — pixel-accurate UI spec for every screen.
- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) — module boundaries and data flow.
- [`docs/BUILD.md`](docs/BUILD.md) — how to build/flash the firmware and run each app.
- [`docs/WIRING.md`](docs/WIRING.md) — hardware wiring reference.
- [`docs/diagrams.md`](docs/diagrams.md) — data flow, state, and sequence diagrams.
- [`docs/FUTURE_EXTENSIONS.md`](docs/FUTURE_EXTENSIONS.md) — how to add cadence/HR/elevation sensors, new BLE fields, etc.

## Components

| Component | Stack | Path |
|---|---|---|
| Firmware | ESP32-S3, Arduino framework, LVGL v9, NimBLE | `firmware/` |
| Android app | Kotlin, Jetpack Compose, Material 3, Room, native Android BLE | `android/` |
| iOS app | Swift, SwiftUI, CoreBluetooth, SwiftData | `ios/` |

## License

Proprietary — RideDial project. See individual component READMEs for
third-party license notices (LVGL, fonts, etc).
