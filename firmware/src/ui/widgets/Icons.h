// Vector icon primitives, per docs/DESIGN_SPEC.md "Assets": "No bitmap
// assets -- every icon is a simple vector drawn with primitives ... draw
// with lv_canvas/lv_draw primitives ... do not require external image
// files." Coordinates below are taken directly from the SVG paths in
// design/design_handoff_ridedial/RideDial.dc.html and
// "RideDial Screens.dc.html" (canonical visual reference), scaled to the
// requested pixel size at creation time.
//
// Each Icons::xxx() call creates a small lv_obj sized to (size, size) with
// a custom LV_EVENT_DRAW_MAIN callback; caller positions it with
// lv_obj_align/lv_obj_set_pos like any other widget.
#pragma once

#include <lvgl.h>

namespace rd::ui::widgets::icons {

// Bluetooth "rune" glyph: SVG path
// "M4 4.5 L12 11.5 L8 15 L8 1 L12 4.5 L4 11.5" in a 16x16 viewBox --
// a single 6-point polyline, stroke width scales with `size`.
// Used on: status rows (blue), Settings Bluetooth row (blue), BT pairing
// icon chip (blue, larger).
lv_obj_t* bluetooth(lv_obj_t* parent, int32_t size, lv_color_t color);

// Sun glyph: filled center disc + 8 radial rays. `color` = ZONE_EASY/
// #ffc53d per docs/DESIGN_SPEC.md weather glyph.
lv_obj_t* sun(lv_obj_t* parent, int32_t size, lv_color_t color);

// Cloud glyph: single filled blob (approximated from 3 overlapping filled
// circles, the classic "cloud from circles" construction, matching the
// SVG blob path's silhouette closely at icon scale). `color` = CLOUD_GRAY.
lv_obj_t* cloud(lv_obj_t* parent, int32_t size, lv_color_t color);

// Rain glyph: cloud (gray) + 3 short diagonal droplet lines (blue) below it.
lv_obj_t* rain(lv_obj_t* parent, int32_t size, lv_color_t cloudColor, lv_color_t dropColor);

// Crescent moon glyph (night mode row icon): large filled disc with a
// second, smaller disc in the background color offset to the upper-right,
// carving out the crescent -- exactly how the SVG path
// "M8 1 a7 7 0 1 0 7 7 a5.5 5.5 0 0 1 -7 -7 Z" is constructed
// geometrically (big circle minus an offset circle).
lv_obj_t* moon(lv_obj_t* parent, int32_t size, lv_color_t color, lv_color_t bgColor);

// Brightness row icon: small ringed dot + 4 cardinal tick marks (N/S/E/W),
// per the Settings row SVG (circle r=3 stroke + 4 lines).
lv_obj_t* brightnessDial(lv_obj_t* parent, int32_t size, lv_color_t color);

// Solid triangle (play glyph). `apexRight` true draws pointing right
// (the standard play glyph orientation used everywhere in the spec).
// Filled via horizontal scanline draws (lv_draw_line), since LVGL has no
// filled-polygon primitive exposed at the widget-draw-event level.
lv_obj_t* playTriangle(lv_obj_t* parent, int32_t width, int32_t height, lv_color_t color);

}  // namespace rd::ui::widgets::icons
