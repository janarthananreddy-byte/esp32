# RideDial UI Design Specification

Canonical pixel-accurate spec extracted from `design/design_handoff_ridedial/`.
Screen is a **412×412 circular canvas** (Waveshare 1.47" round LCD). All
coordinates below are 1:1 device pixels. This is the single source of truth
for firmware (LVGL) UI and for mobile-app visual style (adapted to
rectangular phone screens, same tokens/mood).

## Design Tokens

**Colors**
| Token | Hex | Use |
|---|---|---|
| Background | `#000000` | screen background |
| Card surface | `#141518` | list rows |
| Track surface | `#1d1e22` | gauges/track, icon chips |
| Ring tick track | `#26272c` | unfilled ring ticks |
| Divider | `#26262a` | thin dividers |
| Text primary | `#f4f2ec` | headline text |
| Text secondary | `#9a9d9a` | labels |
| Text tertiary | `#5a5d62` | dim/footer text |
| Idle dot | `#3a3d42` | BT list idle status dot |
| Accent (default) | `#4cc38a` | green accent, configurable |
| Accent alt 1 | `#ff7a2f` | orange accent option |
| Accent alt 2 | `#5a9bff` | blue accent option |
| Accent alt 3 | `#d7ff3e` | lime accent option |
| Speed zone EASY | `#ffc53d` | speed ≤ 18 km/h (≤ 11.2 mph) |
| Speed zone STEADY | `#4cc38a` | 18.1–25 km/h (11.3–15.5 mph) |
| Speed zone FAST | `#ff5c3a` | > 25 km/h (> 15.5 mph) |
| Bluetooth blue | `#5a9bff` | BT icon |
| BT icon bg (pairing) | `#10233f` | BT icon chip on pairing screen |
| Cloud gray | `#aeb4bc` | weather cloud icon |
| Connecting yellow | `#ffc53d` | BT connecting state |
| Connected green | `#4cc38a` | BT connected state |

**Typography**
- Numerals / clock / big numbers: **Barlow Condensed**, weights 600/700
- Labels / body / UI text: **Archivo**, weights 400–800
- Micro-labels: 10–13px Archivo 600, letter-spacing 0.2–0.3em, UPPERCASE

**Radii**: list rows 14px; buttons/status dots fully round; screen itself is a circle Ø412.

## Screens

### 1. Boot / Loading
- Spinning ring at center (206,206), r=192, stroke 10px, track `#1d1e22`; green (`#4cc38a`) arc = 22% of circumference, round caps, rotates 360°/1.6s linear infinite.
- Center wordmark "RIDEDIAL": Barlow Condensed 700 64px, letter-spacing .04em — "RIDE" white (`#f4f2ec`), "DIAL" accent green.
- Below: "STARTING UP", 12px Archivo 600, letter-spacing .3em, `#9a9d9a`.
- Three 6px dots, accent green, opacity pulses 1.2s cycle staggered 0.2s each (rd-dots: 0%/20% opacity .2, 50% opacity 1, 100% opacity .2).
- Transitions to Start screen via fade when init completes (~1.5–3s).

### 2. Start Ride
- Clock, top 52px, centered, Barlow Condensed 700 34px, white.
- Status row, top 96px: bluetooth icon (blue path) + temp text "18°C", 13px Archivo 600 `#9a9d9a`, gap 9px.
- Center Ø150px START button at (206,206): accent-green filled circle, black play triangle (46×52, apex offset +8px right of center). Pulsing halo ring behind: scale 1→1.9, opacity .5→0, ease-out, 1.8s infinite.
- Pressed/hover state: lighten accent (e.g. `#5ad49a` for default green).
- "START RIDE" label, bottom 78px, 13px Archivo 600, letter-spacing .3em, `#9a9d9a`.
- "LAST · 5.30 KM · 21.4 AVG" bottom 44px, 11px Archivo 600, `#5a5d62` — summary of last ride (distance + avg speed in active units).
- Tap/press center button → navigate to Ride Dashboard and start a ride session.

### 3. Ride Dashboard (canonical — main screen)
**Outer speed ring** (SVG circle center 206,206, r=192):
- 100 segmented ticks, stroke-width 16, dash pattern `.42 .58` of `1/100` circumference (pathLength=100).
- Arc spans 200° total, `transform: rotate(170deg)` about center — i.e. starts at bottom-left (roughly 8 o'clock, at the same height as the SPEED label) sweeping clockwise over the top and ending bottom-right (4 o'clock), leaving a 160° gap at the bottom.
- Unfilled ticks: `#26272c`. Filled ticks: colored by current speed zone; fill length = `min(200, speed/maxSpeed * 200)` degrees where maxSpeed = 45 km/h (28 mph). Color transitions over 0.8s.
- Ring track masked so ticks only render within the 200° arc span (spanMask), fill masked separately (fillMask) with its own dasharray.

**Center content (top → bottom, all horizontally centered):**
1. Status row, top 38px: bluetooth glyph (blue `#5a9bff`) · weather icon (sun `#ffc53d`, cloud `#aeb4bc`, or rain-cloud+3 blue drops, mutually exclusive by current condition) · temperature text — 15px Archivo 600 `#9a9d9a`, gap 11px.
2. Clock, top 60px: Barlow Condensed 700 40px, white, `HH:MM` 24h.
3. Speed block, top 106px:
   - Big number: Barlow Condensed 700 118px, line-height 1, color = current zone color, 1 decimal place.
   - Label directly below (margin-top 3px): "SPEED {UNIT} · {ZONE}" 12px Archivo 600, letter-spacing .26em, `#9a9d9a`, with the zone word itself colored by zone.
   - Music row (margin-top 12px): Ø24px `#1d1e22` circle containing small white play triangle (9×10, offset 1px), gap 8px, then track title 13px Archivo 600 white, ellipsized, max-width 180px.
4. Bottom stat row, bottom 52px, two columns gap 36px with 1px `#26262a` vertical divider between:
   - Left: **DIST** — remaining distance, Barlow Condensed 700 38px white, 2 decimals; label "DIST {UNIT}" 10px Archivo 600, letter-spacing .2em, `#9a9d9a`, margin-top 4px.
   - Right: **SEGMENT** — elapsed time `mm:ss`, Barlow Condensed 700 38px colored by accent (not zone); label "SEGMENT" same style as DIST label.

**Behavior**
- Speed zone coloring (number, ring fill, zone word) all animate color together over ~0.8s on zone change.
- Ring fill updates on every sensor tick.
- Km-crossed chime: two-tone beep (sine 880Hz then 1320Hz, 0.18s apart, ~0.16s exponential decay each) — implement on buzzer/piezo if present, else omit on hardware without audio.
- 60fps target for needle/number/ring animation via LVGL animation timers, not per-frame recompute of static layout.

### 4. Settings Menu
- Title "SETTINGS" top 44px, centered, 13px Archivo 600, letter-spacing .3em, `#9a9d9a`.
- 4 rows in a vertical list, inset 76px left/right, gap 8px between rows. Row: `#141518` bg, radius 14px, padding 13px/16px, icon (~15px) + name (15px Archivo 600, flex-grow) + right-aligned value (12px Archivo 600). Hover/press state `#1d1e22`.
  1. Bluetooth (icon: BT rune, blue) → value "ON" in accent green
  2. Brightness (icon: sun/gear dial) → value "80%" in `#9a9d9a`
  3. Units (icon: "KM" text badge) → value "METRIC" in `#9a9d9a`
  4. Night mode (icon: moon) → value "AUTO" in `#9a9d9a`
- Footer "v{firmwareVersion} · RIDEDIAL" bottom 40px, 11px Archivo 600, `#5a5d62`.
- Tapping a row opens its detail/adjust screen (brightness slider, units toggle, night-mode cycle, BT screen).

### 5. Bluetooth Pairing
- Title "BLUETOOTH" top 44px, same style as Settings title.
- Ø54px icon chip centered, top 76px: bg `#10233f`, BT glyph blue `#5a9bff`. Pulsing halo (opacity .4, scale per rd-pulse) while scanning or connecting.
- Status line top 142px, centered, 12px Archivo 600 `#9a9d9a`: "Scanning for devices" (idle/scanning) or "Connecting to {device}…" (connecting).
- Device list, inset 84px, gap 8px, top 172px, same row style as Settings rows:
  - 8px status dot: green (`#4cc38a`) connected · yellow (`#ffc53d`) connecting · `#3a3d42` idle/paired-off
  - Device name 14px Archivo 600
  - State text 11px Archivo 600, right-aligned: "CONNECTED" (green) / "CONNECTING…" (yellow, animated ellipsis) / "PAIR" (dim `#5a5d62`)
- Footer "TAP TO PAIR · HOLD TO FORGET" bottom 40px, 11px `#5a5d62`.
- Tap row → state → CONNECTING (~2.2s handshake) → CONNECTED. Only one device connected per device type/role at a time. Long-press → forget/unpair.

## Assets
No bitmap assets — every icon (bluetooth rune, sun/cloud/rain, play triangle, gear/moon/KM glyph) is a simple vector drawn with primitives. On firmware, draw with `lv_canvas`/`lv_draw` primitives or precompiled LVGL images exported from the vector paths; do not require external image files. Fonts: Barlow Condensed (600/700) and Archivo (400–800) — convert to LVGL C font files (subset to digits, uppercase, common punctuation, degree sign to save flash) via `lv_font_conv`.
