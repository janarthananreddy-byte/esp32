# Handoff: RideDial — 1.47″ Round Bike Computer UI

## Overview
RideDial is a complete UI for a bike computer running on a **Waveshare 1.47″ circular display (412 × 412 px)** — e.g. an ESP32-class board driving a round LCD/AMOLED. Five screens: boot loading, start ride, main ride dial, settings menu, and Bluetooth pairing.

**Likely target: embedded C/C++ with LVGL** (or similar) on the device itself. If instead you're building a companion/simulator app, recreate in that codebase's framework. Either way, all coordinates below are 1:1 device pixels on a 412 × 412 circular canvas — copy them directly.

## About the Design Files
The bundled `.dc.html` files are **design references created in HTML** — live prototypes showing intended look and behavior, NOT production code. Recreate them in the target environment (LVGL widgets/canvas drawing for firmware; React/etc. for a simulator) using its established patterns.

- `RideDial.dc.html` — the main ride screen (canonical, most refined)
- `RideDial Screens.dc.html` — all five screens on one canvas (boot, start, ride, settings, bluetooth)

## Fidelity
**High-fidelity.** Colors, typography, spacing and coordinates are final. Recreate pixel-perfectly.

## Design Tokens
Colors:
- Background: `#000000` (pure black — battery-friendly on OLED)
- Card/track surfaces: `#141518` (list rows), `#1d1e22` (gauges/track), `#26272c` (ring tick track)
- Primary text: `#f4f2ec` · Secondary/labels: `#9a9d9a` · Tertiary/dim: `#5a5d62`
- Accent (default green): `#4cc38a` (tweakable: `#ff7a2f`, `#5a9bff`, `#d7ff3e`)
- Speed zones: EASY yellow `#ffc53d` (≤ 18 km/h) · STEADY green `#4cc38a` (18.1–25) · FAST red `#ff5c3a` (> 25)
- Bluetooth blue: `#5a9bff` (icon bg on pairing screen: `#10233f`)
- Cloud gray: `#aeb4bc`

Typography:
- Numerals / clock: **Barlow Condensed** 600/700
- Labels / body: **Archivo** 400–800
- Micro-labels: 10–13px Archivo 600, letter-spacing `.2em`–`.3em`, UPPERCASE
- (In LVGL: use a condensed numeric font for the big numbers, a neutral grotesque for labels.)

Radii: list rows 14px; buttons/dots fully round. Screen is a circle Ø412.

## Screens

### 1. Boot loading (power on/off)
- Spinning ring: r=192, stroke 10, track `#1d1e22`, green arc 22% of circumference, rounded caps, rotates 360° every 1.6s (linear, infinite)
- Center: wordmark "RIDEDIAL" — Barlow Condensed 700 64px, "RIDE" white + "DIAL" green
- Below: "STARTING UP" 12px Archivo 600, ls .3em, `#9a9d9a`
- Three 6px green dots, opacity pulsing (1.2s cycle, 0.2s stagger)

### 2. Start ride
- Clock top center (top: 52px): Barlow Condensed 700 34px
- Status row (top: 96px): bluetooth icon + "18°C", 13px `#9a9d9a`
- Center: Ø150px green (`#4cc38a`) circular START button with black play triangle (46×52); pulsing halo ring behind (scale 1→1.9, opacity .5→0, 1.8s ease-out infinite). Hover/pressed: `#5ad49a`
- "START RIDE" 13px ls .3em `#9a9d9a` (bottom: 78px)
- "LAST · 5.30 KM · 21.4 AVG" 11px `#5a5d62` (bottom: 44px)

### 3. Ride screen (main dial) — canonical spec in RideDial.dc.html
Outer ring (speed gauge):
- Segmented ticks on circle r=192, stroke-width 16; 100 ticks (dash pattern .42/.58 of 1/100 circumference)
- Arc spans **200°**, starting at rotate(170°) from 3 o'clock — i.e. starts left at the height of the SPEED label, sweeps over the top, ends right at the same height
- Unfilled ticks `#26272c`; filled ticks colored by current speed zone (yellow/green/red), fill proportional to speed / 45 km/h max (28 mph); color transition .8s

Content (top → bottom, all centered):
- Status row (top: 38px): Bluetooth icon (blue `#5a9bff`) · weather icon (sun `#ffc53d` / cloud `#aeb4bc` / rain cloud + 3 blue drops) · temp "18°C" — 15px Archivo 600 `#9a9d9a`
- Clock (top: 60px): Barlow Condensed 700 40px white
- Speed (top: 106px): Barlow Condensed 700 118px, colored by zone
- Label: "SPEED KM/H · STEADY" 12px ls .26em, `#9a9d9a`, zone word colored
- Music row (12px below label): Ø24px `#1d1e22` circle with white play triangle + track title 13px 600 white, ellipsized at 180px
- Bottom row (bottom: 52px): two columns, gap 36px, 1px `#26262a` divider
  - DIST: remaining km, Barlow Condensed 700 38px white + "DIST KM" 10px label
  - SEGMENT: elapsed mm:ss in accent green + "SEGMENT" 10px label

### 4. Settings menu
- Title "SETTINGS" (top: 44px) 13px ls .3em `#9a9d9a`
- 4 list rows (left/right inset 76px, gap 8px): `#141518` bg, radius 14px, padding 13×16; hover `#1d1e22`
  - Bluetooth → value "ON" in green
  - Brightness → "80%"
  - Units → "METRIC"
  - Night mode → "AUTO"
- Row anatomy: 15px icon · name 15px Archivo 600 · right-aligned value 12px
- Footer "v1.2.0 · RIDEDIAL" 11px `#5a5d62` (bottom: 40px)

### 5. Bluetooth pairing
- Title "BLUETOOTH" (top: 44px)
- Ø54px `#10233f` circle with blue BT icon; pulsing halo when scanning/connecting
- Status line: "Scanning for devices" / "Connecting to <device>…" 12px `#9a9d9a`
- Device list (inset 84px, gap 8px), same row style as settings: status dot (8px: green connected / yellow connecting / `#3a3d42` idle) · name 14px · state text 11px ("CONNECTED" green / "CONNECTING…" yellow animated dots / "PAIR" dim)
- Footer: "TAP TO PAIR · HOLD TO FORGET"

## Interactions & Behavior
- **Speed zone coloring**: number + ring + zone word all share zone color; animate color change ~0.8s
- **Ring fill**: proportional to speed, updates every tick (1s in prototype; use real sensor rate)
- **Km chime**: each whole km crossed → two-tone beep (sine 880 Hz then 1320 Hz, 0.18s apart, ~0.16s decay each)
- **BT pairing**: tap row → CONNECTING (yellow, animated dots, pulsing icon) → CONNECTED (green) after handshake; only one device shown connected per type
- **Start button**: pulse halo continuously; press → navigate to ride screen
- **Boot**: spinner + dots until init complete → start screen

## State Management
- `speedKmh` (float, from sensor), derived: zone, ring fill fraction, display string (1 decimal)
- `distRemainingKm` (float, 2 decimals), `segmentElapsedSec` (mm:ss)
- `clock` (HH:MM), `tempC`, `weather` (sunny/cloudy/rainy), `btConnected` (bool)
- `units` (metric/imperial — converts speed, dist, temp)
- `track` (string), `lastKmCrossed` (int, for chime trigger)
- BT screen: `scanning`, `connectingDevice`, `connectedDevice`

## Assets
No bitmaps — all icons are simple vector shapes (bluetooth rune, wifi arcs, sun/cloud/rain, play triangles) drawn as paths; redraw natively (LVGL: lv_canvas/lv_img from SVG-converted, or draw primitives). Fonts: Barlow Condensed + Archivo (Google Fonts; convert to LVGL fonts for firmware).

## Files
- `RideDial.dc.html` — main ride screen (canonical)
- `RideDial Screens.dc.html` — all 5 screens
- `Outer Ring Options.dc.html` — earlier ring explorations (reference only)
