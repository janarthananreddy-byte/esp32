# Build Instructions

## Firmware (`firmware/`)

Requires [PlatformIO](https://platformio.org/) (CLI or VS Code extension).

```bash
cd firmware
pio run -e ridedial-esp32s3           # build
pio run -e ridedial-esp32s3 -t upload # flash over USB
pio device monitor -b 115200          # serial log
pio test -e native                    # run native unit tests (no hardware)
```

Fonts: LVGL C font files under `firmware/src/ui/theme/fonts/` are pre-generated
from Barlow Condensed / Archivo via `lv_font_conv`; regenerate with:

```bash
cd firmware/tools
./gen_fonts.sh
```

First boot performs a LittleFS format if no filesystem is detected; ride
history/settings persist across resets after that.

## Android (`android/`)

Requires Android Studio (Koala+) / JDK 17.

```bash
cd android
./gradlew assembleDebug      # build debug APK
./gradlew installDebug       # install on connected device/emulator
./gradlew test               # unit tests
./gradlew connectedAndroidTest  # instrumented tests
```

Minimum SDK 26 (Android 8, required for BLE bonding APIs used), target/compile
SDK 34. Bluetooth permissions (`BLUETOOTH_SCAN`, `BLUETOOTH_CONNECT`,
`ACCESS_FINE_LOCATION` on API<31) are requested at runtime from the pairing
screen.

## iOS (`ios/`)

Requires Xcode 15+, macOS.

```bash
cd ios
open RideDial.xcodeproj
# or, headless:
xcodebuild -project RideDial.xcodeproj -scheme RideDial -destination 'generic/platform=iOS' build
xcodebuild test -project RideDial.xcodeproj -scheme RideDial -destination 'platform=iOS Simulator,name=iPhone 15'
```

`Info.plist` declares `NSBluetoothAlwaysUsageDescription` and background
mode `bluetooth-central` for reconnect-while-backgrounded support.

## End-to-End Bring-Up

1. Flash firmware, confirm it boots to the Start screen and advertises as
   `RideDial-XXXX`.
2. Install either mobile app, open Pairing screen, tap the device to bond.
3. Confirm Device Info / Battery read successfully (proves GATT + JSON codec
   round-trip on both sides).
4. Start a ride on-device; confirm the phone Dashboard updates at ~1Hz from
   Ride Data notifications.
5. Toggle a Settings value on the phone; confirm it applies on-device and
   the phone receives the merged-settings notify-back.
