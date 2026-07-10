# Future Extension Guide

## Adding a new sensor (cadence, heart rate, elevation)

The `RideSnapshot`/Ride Data JSON already reserves `cadence`, `heartRate`,
and `elevationM` as `null` fields (see `docs/BLE_PROTOCOL.md` §3.3) so
adding a sensor is additive, not breaking:

1. Firmware: add a driver under `firmware/src/sensor/` (e.g. `Cadence.h/.cpp`
   for a BLE/ANT+ cadence sensor, or a barometric altimeter driver for
   elevation) implementing a small `read()`/callback interface.
2. Wire it into `ride/RideManager` — add the field to the internal
   `RideSnapshot` struct and populate it once the sensor is present;
   otherwise leave it unset so the JSON serializer emits `null`.
3. Bump `protocolVersion` in Device Info only if you change field
   *semantics*; adding a previously-`null` field does not require a bump —
   apps already tolerate unknown/absent/null fields per §5 of the protocol
   doc.
4. Mobile apps: extend the shared `RideSnapshot` model (Kotlin data
   class / Swift struct) with the new field, surface it in the Dashboard UI
   and Ride History detail screen.

## Adding a new BLE characteristic

1. Pick the next UUID in sequence (`8e40000b-...`, `8e40000c-...`, ...) and
   add a row to the table in `docs/BLE_PROTOCOL.md` — this file is the
   contract; update it first, in the same PR as the code.
2. Firmware: register the characteristic in
   `firmware/src/bluetooth/GattServer.cpp`, add a codec in
   `firmware/src/bluetooth/codecs/`.
3. Android: add to `android/.../ble/RideDialGattProfile.kt` and a codec in
   `android/.../ble/codec/`.
4. iOS: add to `ios/RideDial/BLE/RideDialGattProfile.swift` and a codec in
   `ios/RideDial/BLE/Codec/`.

## Multi-device support (e.g. external HR strap, cadence sensor)

Current architecture assumes the phone is the single BLE central talking to
one RideDial peripheral. To support the device itself acting as a BLE
*central* to third-party ANT+/BLE sensors (HR straps, power meters):
- Add a `firmware/src/sensor/ble_central/` module using NimBLE's client
  role concurrently with the GATT server role (NimBLE supports simultaneous
  central+peripheral).
- Feed decoded values into the same `RideManager` snapshot fields
  (`cadence`, `heartRate`) so no downstream (UI/BLE-to-phone) change is
  needed.

## Maps / offline routing

`navigation/` currently only renders turn instructions pushed from the
phone (the phone does routing). A future on-device routing feature would
add a `firmware/src/navigation/router/` module and a local map-tile cache
in `storage/`; the BLE Navigation characteristic contract would stay the
same on the phone side (phone still pushes GPS-derived reroutes) or the
device could switch to consuming raw GPS itself via `gps/`.

## OTA rollback

`ota/` marks the new partition bootable only after `commit`; ESP-IDF's
`esp_ota_mark_app_valid_cancel_rollback()` should be called early in
`main.cpp` startup once the app confirms it's healthy (e.g. LVGL
initialized, BLE stack up). If startup crashes before that call, the
bootloader automatically rolls back to the previous partition on next
boot — this is already enabled via the `partitions.csv` two-app-slot
layout; no extra app code is required beyond calling the confirm function,
which `firmware/src/ota/OtaManager.cpp` does.

## Theming / accent colors

Accent color is a single hex value flowing through Settings
(`accentColor`). To add a new preset, just add it to the mobile app's
color picker UI — firmware applies whatever hex it's given, no firmware
change needed unless you want to constrain the palette on-device too (see
`firmware/src/ui/theme/Theme.h`).
