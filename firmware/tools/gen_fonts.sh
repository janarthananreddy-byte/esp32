#!/usr/bin/env bash
# Generates the LVGL v9 C font files declared as `extern` in
# src/ui/theme/fonts/ridedial_fonts.h, using lv_font_conv.
#
# Requires (not installed in this sandbox -- run on a dev machine):
#   npm install -g lv_font_conv
# and the source TTFs placed in firmware/tools/fonts_src/:
#   fonts_src/BarlowCondensed-Bold.ttf     (weight 700)
#   fonts_src/Archivo-SemiBold.ttf          (weight 600)
#
# Usage: run from either `firmware/` (./tools/gen_fonts.sh) or
# `firmware/tools/` (./gen_fonts.sh) -- see docs/BUILD.md's Firmware
# section, which documents the latter. Paths are resolved relative to this
# script's own location so both invocations work identically.
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="${SCRIPT_DIR}/fonts_src"
OUT_DIR="${SCRIPT_DIR}/../src/ui/theme/fonts"
BPP=4  # 4-bit anti-aliasing; good tradeoff of size vs quality for this panel

BARLOW_700="${SRC_DIR}/BarlowCondensed-Bold.ttf"
ARCHIVO_600="${SRC_DIR}/Archivo-SemiBold.ttf"

# Digits + punctuation actually used by numeric/clock displays:
# 0-9 : . ° (space, colon, period, degree sign)
NUMERIC_RANGE="0x20,0x2E,0x30-0x39,0x3A,0xB0"

# Uppercase labels + the punctuation used in micro-labels/footers:
# space ' · - … % A-Z 0-9 (KM badge, footers, list values all reuse this set)
LABEL_RANGE="0x20,0x25,0x27,0x2D,0x2E,0x30-0x39,0x41-0x5A,0xB7,0x2026"

if [[ ! -f "$BARLOW_700" || ! -f "$ARCHIVO_600" ]]; then
  echo "Missing source TTFs in ${SRC_DIR}/ -- see this script's header comment." >&2
  echo "This is expected in the sandbox that generated this repo; run on a machine" >&2
  echo "with the real font files and lv_font_conv installed." >&2
  exit 1
fi

gen_barlow() {
  local size="$1"
  local out="${OUT_DIR}/rd_font_barlow_700_${size}.c"
  echo "Generating ${out}"
  lv_font_conv \
    --font "$BARLOW_700" --size "$size" --bpp "$BPP" \
    --format lvgl --lv-include lvgl.h \
    --range "$NUMERIC_RANGE" \
    -o "$out" \
    --force-fast-kern-format \
    --lv-font-name "rd_font_barlow_700_${size}"
}

gen_archivo() {
  local size="$1"
  local out="${OUT_DIR}/rd_font_archivo_600_${size}.c"
  echo "Generating ${out}"
  lv_font_conv \
    --font "$ARCHIVO_600" --size "$size" --bpp "$BPP" \
    --format lvgl --lv-include lvgl.h \
    --range "$LABEL_RANGE" \
    -o "$out" \
    --force-fast-kern-format \
    --lv-font-name "rd_font_archivo_600_${size}"
}

# Keep this list in sync with src/ui/theme/fonts/ridedial_fonts.h.
for size in 13 34 38 40 64 118; do
  gen_barlow "$size"
done

for size in 10 11 12 13 14 15; do
  gen_archivo "$size"
done

echo "Done. Generated .c files are in ${OUT_DIR}/ and will be picked up by"
echo "PlatformIO's automatic src/ globbing on the next build."
