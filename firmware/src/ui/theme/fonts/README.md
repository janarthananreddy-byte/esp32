# Fonts

RideDial's UI fonts are **not vendored as binaries in this repo**. Per
`docs/DESIGN_SPEC.md`:

> Numerals / clock / big numbers: Barlow Condensed, weights 600/700
> Labels / body / UI text: Archivo, weights 400-800

Only the specific weight/pixel-size combinations actually used by a screen
(see `ridedial_fonts.h`'s comments, each tied to a docs/DESIGN_SPEC.md
element) are generated, and each is subset to the glyphs that element
actually needs, to save flash:

- Big numerals (speed, clock, stats): digits `0-9`, `:`, `.`, `°`
- Wordmark / uppercase labels: `A-Z`, space, `·`, `%`, `-`, ellipsis `…`

## Generating

1. Obtain `Barlow Condensed` (weight 700) and `Archivo` (weight 600) as TTF
   files (Google Fonts, OFL-licensed) — not included here.
2. Install `lv_font_conv` (`npm install -g lv_font_conv`) and place the TTFs
   in `firmware/tools/fonts_src/`:
   - `fonts_src/BarlowCondensed-Bold.ttf`
   - `fonts_src/Archivo-SemiBold.ttf`
3. Run the generator (see `docs/BUILD.md`'s Firmware section):
   ```bash
   cd firmware/tools
   ./gen_fonts.sh
   ```
   It writes one `rd_font_<family>_<weight>_<size>.c` per entry in
   `ridedial_fonts.h` into this directory (`src/ui/theme/fonts/`).
4. Add the generated `.c` files to the PlatformIO build (they're picked up
   automatically since PlatformIO globs all `.c`/`.cpp` under `src/`).

## Why extern declarations without the binaries

This sandbox has no `lv_font_conv`/npm toolchain available, so the actual
bitmap font C arrays can't be produced here. `ridedial_fonts.h` declares
every font the UI code references as `extern const lv_font_t`, so the rest
of the firmware compiles and links correctly once the real generated `.c`
files are dropped into this directory by `tools/gen_fonts.sh` on a machine
that has the toolchain.
