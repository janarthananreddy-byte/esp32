# RideDial BLE Protocol Specification v1.0

This is the **authoritative, shared contract** between the ESP32 firmware and
both mobile companion apps (Android/Kotlin, iOS/Swift). All three codebases
MUST use the exact UUIDs and JSON field names defined here. Do not diverge —
if a platform needs a field that doesn't exist yet, add it here first.

Transport: **Bluetooth Low Energy only** (no Classic BT). GATT server runs on
the ESP32 (peripheral); phone is the GATT client (central).

## 1. Advertising

- Device name: `RideDial-XXXX` (XXXX = last 2 bytes of MAC, uppercase hex)
- Advertises the primary service UUID below in the AD payload so apps can
  filter scan results without connecting.
- Uses LE Secure Connections pairing with bonding (encrypted link) — see §7.

## 2. Service & Characteristic UUIDs

Base pattern: `8e4000XX-f315-4f60-9fb8-524944454449` (the last 12 hex digits,
`524944454449`, spell `RIDEDI` in ASCII — a fixed, memorable suffix unique to
this product; do not reuse for other services).

| Name | UUID | Properties | Payload |
|---|---|---|---|
| **RideDial Service** | `8e400000-f315-4f60-9fb8-524944454449` | — | primary service |
| Device Info | `8e400001-f315-4f60-9fb8-524944454449` | Read | JSON, §3.1 |
| Battery | `8e400002-f315-4f60-9fb8-524944454449` | Read, Notify | JSON, §3.2 |
| Ride Data | `8e400003-f315-4f60-9fb8-524944454449` | Notify | JSON, §3.3 |
| Music Control | `8e400004-f315-4f60-9fb8-524944454449` | Read, Write, Notify | JSON, §3.4 |
| Navigation | `8e400005-f315-4f60-9fb8-524944454449` | Write | JSON, §3.5 |
| Settings | `8e400006-f315-4f60-9fb8-524944454449` | Read, Write, Notify | JSON, §3.6 |
| Weather | `8e400007-f315-4f60-9fb8-524944454449` | Write | JSON, §3.7 |
| Notifications | `8e400008-f315-4f60-9fb8-524944454449` | Write | JSON, §3.8 |
| OTA Control | `8e400009-f315-4f60-9fb8-524944454449` | Write, Notify | JSON, §3.9 |
| OTA Data | `8e40000a-f315-4f60-9fb8-524944454449` | Write (no response) | raw binary chunks, §3.9 |

All JSON characteristics use **compact UTF-8 JSON** (no pretty-printing) to
minimize bytes. Values exceeding MTU (default negotiated to 247 bytes; ESP32
requests `esp_ble_gatt_set_local_mtu(247)`) are not expected for these
payloads except OTA Data, which is raw binary and chunked to
`MTU - 3` bytes per write.

Direction key: **Device→Phone** = firmware notifies/reads; **Phone→Device** =
app writes.

## 3. Characteristic Payloads

### 3.1 Device Info — Read only — Device→Phone
```json
{
  "model": "RideDial ESP32-S3",
  "firmware": "1.2.0",
  "hardware": "rev-B",
  "serial": "RD-0001A3F9",
  "protocolVersion": 1
}
```

### 3.2 Battery — Read + Notify (on >=1% change or charge-state change) — Device→Phone
```json
{ "level": 82, "charging": false, "voltageMv": 3980, "lowBattery": false }
```

### 3.3 Ride Data — Notify @ 1Hz while riding — Device→Phone
The canonical example from the product brief:
```json
{
  "speed": 22.4,
  "distance": 15.3,
  "rideTime": 4521,
  "battery": 82,
  "temperature": 29,
  "weather": "Sunny",
  "music": "Believer",
  "artist": "Imagine Dragons"
}
```
Full field set actually emitted by firmware (superset used for the dashboard
and ride-history sync; mobile apps should read what they need and ignore
the rest):
```json
{
  "state": "riding",
  "speed": 22.4,
  "avgSpeed": 19.8,
  "maxSpeed": 31.2,
  "distance": 15.3,
  "distanceRemaining": 2.4,
  "tripTimeSec": 4521,
  "movingTimeSec": 4110,
  "segmentElapsedSec": 92,
  "calories": 412,
  "cadence": null,
  "heartRate": null,
  "elevationM": null,
  "battery": 82,
  "temperature": 29,
  "weather": "sunny",
  "music": "Believer",
  "artist": "Imagine Dragons",
  "units": "metric",
  "lastKmCrossed": 15,
  "timestamp": 1735500000
}
```
`state` ∈ `idle | riding | paused`. `units` reflects device display units
(firmware converts internally; apps may independently convert for their own
UI). `cadence`/`heartRate`/`elevationM` are `null` until those sensor types
are implemented (reserved fields, see `docs/FUTURE_EXTENSIONS.md`).

### 3.4 Music Control — Read/Write/Notify — bidirectional
Device→Phone (notify, on track change) and Read response — "now playing" state:
```json
{ "type": "nowPlaying", "track": "Believer", "artist": "Imagine Dragons", "album": "Evolve", "isPlaying": true, "volume": 70, "source": "spotify" }
```
Phone→Device (write) — same shape, sent whenever the phone-side player state changes so firmware can render the music row.

Phone←Device or Device←Phone control commands (write from either side is not
applicable; commands always flow **Device→Phone** as a write is not possible
from firmware to phone — instead firmware writes are not used here. Control
button presses on the device are sent Device→Phone via a `notify` with
`type:"command"`, and the phone acts on it against the OS media session):
```json
{ "type": "command", "action": "play" }
{ "type": "command", "action": "pause" }
{ "type": "command", "action": "next" }
{ "type": "command", "action": "previous" }
{ "type": "command", "action": "volume", "value": 60 }
```
`source` ∈ `spotify | apple_music | youtube_music | phone`.

### 3.5 Navigation — Write only — Phone→Device
```json
{
  "active": true,
  "nextTurn": "left",
  "distanceM": 240,
  "street": "Baker Street",
  "eta": "18:42",
  "etaMinutes": 12
}
```
`nextTurn` ∈ `left | right | slight_left | slight_right | uturn | straight | arrive`. Send `{"active": false}` to clear the nav overlay.

### 3.6 Settings — Read/Write/Notify — bidirectional (device is source of truth; notifies on change from either side)
```json
{
  "theme": "dark",
  "brightness": 80,
  "units": "metric",
  "clockFormat": "24h",
  "autoSleepSec": 30,
  "screenTimeoutSec": 60,
  "accentColor": "#4cc38a",
  "nightMode": "auto",
  "bluetoothEnabled": true
}
```
App writes a partial or full object to change settings (firmware merges by
key); firmware notifies the full object back after applying so all
connected clients stay in sync.

### 3.7 Weather — Write only — Phone→Device
```json
{ "temperature": 18, "condition": "sunny", "icon": "sunny", "humidity": 55, "windKph": 12 }
```
`condition`/`icon` ∈ `sunny | cloudy | rainy` (maps directly to the three ring-screen weather glyphs).

### 3.8 Phone Notifications — Write only — Phone→Device
```json
{ "type": "whatsapp", "title": "Jane Doe", "body": "On my way!", "id": 10234 }
```
`type` ∈ `call | sms | whatsapp | telegram | signal | messenger | email`. For
`type:"call"`, `title` is the caller name/number and `body` is empty. Each
type can be toggled on/off from the Settings characteristic
(`notificationTypesEnabled` array) — see extended settings object in
`firmware/src/settings/SettingsManager.h`.

### 3.9 OTA — Control (JSON) + Data (binary)
Control, Phone→Device:
```json
{ "action": "begin", "sizeBytes": 1048576, "sha256": "…", "version": "1.3.0" }
{ "action": "abort" }
{ "action": "commit" }
```
Control, Device→Phone (notify progress + result):
```json
{ "status": "receiving", "progressPct": 42 }
{ "status": "verifying" }
{ "status": "success", "version": "1.3.0" }
{ "status": "error", "code": "sha_mismatch" }
```
Data: raw firmware binary chunks written back-to-back to the OTA Data
characteristic after `begin` is acknowledged; firmware streams each chunk
into the inactive OTA partition (`esp_ota_write`) and validates SHA-256
before `commit` triggers `esp_ota_set_boot_partition` + reboot. See
`docs/sequence-diagrams.md` for the full handshake and
`docs/FUTURE_EXTENSIONS.md` for rollback behavior.

## 4. Timing / Rate Guidance
- Ride Data: 1 Hz while `state != idle`; on connect, one immediate snapshot.
- Battery: on change ≥1% or charge-state flip, min interval 5s.
- Settings: on any change, debounced 250ms.
- Music: on track/play-state change only, not polled.

## 5. Error Handling
- All writes are validated by firmware; malformed JSON is dropped and logged,
  no characteristic write error is raised to avoid stalling the phone's GATT
  stack — instead the Settings/OTA control channel notifies an
  `{"status":"error","code":"..."}` frame where applicable.
- Apps must treat any missing/absent field as "unknown," not zero.

## 6. Reconnection
- Firmware retains bonding info in NVS; on disconnect it re-enters
  advertising with the same identity so the OS-level bond allows silent
  reconnect.
- Apps must implement auto-reconnect using the platform's BLE bond APIs
  (Android: `BluetoothDevice.connectGatt(autoConnect=true)` after first
  bond; iOS: `retrievePeripherals(withIdentifiers:)` + background
  central-manager restoration key) rather than re-scanning every time.

## 7. Security
- LE Secure Connections, MITM protection via Just Works (no I/O capability
  on device) is acceptable for v1; numeric-comparison pairing is used
  automatically if the phone offers a display (handled by the BLE stack, no
  app-level code needed).
- Bonded devices are stored on both sides; "Forget" in the pairing screen
  clears the bond on both the phone (`removeBond`/iOS system settings) and
  firmware (`esp_ble_remove_bond_device`).
