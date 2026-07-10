// Extern declarations for RideDial's LVGL v9 C fonts.
//
// These are NOT vendored in this repo (no binary font .c files are checked
// in). They are generated from the licensed Barlow Condensed / Archivo TTF
// sources by `firmware/tools/gen_fonts.sh` (which wraps `lv_font_conv`) and
// the resulting .c files are expected to live alongside this header at
// build time (see that script + this directory's README.md).
//
// Naming: rd_font_<family>_<weight>_<pixel size>. Only the exact
// weight/size combinations actually called out in docs/DESIGN_SPEC.md are
// declared -- add a new extern + gen_fonts.sh line together if a screen
// needs a new size.
#pragma once

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

// --- Barlow Condensed 700 (numerals / clock / big numbers) -----------------
extern const lv_font_t rd_font_barlow_700_13;   // Settings "KM" units badge
extern const lv_font_t rd_font_barlow_700_34;   // Start screen clock
extern const lv_font_t rd_font_barlow_700_38;   // Dashboard DIST/SEGMENT stat numbers
extern const lv_font_t rd_font_barlow_700_40;   // Dashboard clock
extern const lv_font_t rd_font_barlow_700_64;   // Boot wordmark "RIDEDIAL"
extern const lv_font_t rd_font_barlow_700_118;  // Dashboard big speed number

// --- Archivo 600 (labels / body / UI text / micro-labels) ------------------
extern const lv_font_t rd_font_archivo_600_10;  // DIST/SEGMENT sub-labels
extern const lv_font_t rd_font_archivo_600_11;  // footers, BT state text, "LAST" summary
extern const lv_font_t rd_font_archivo_600_12;  // SPEED micro-label, titles, BT status line
extern const lv_font_t rd_font_archivo_600_13;  // status row text, music title, row micro-labels
extern const lv_font_t rd_font_archivo_600_14;  // BT device name, settings row values
extern const lv_font_t rd_font_archivo_600_15;  // settings/status row primary text

#ifdef __cplusplus
}
#endif
