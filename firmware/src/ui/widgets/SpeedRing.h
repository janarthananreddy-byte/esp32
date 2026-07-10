// SpeedRing — the 100-segment speed ring from docs/DESIGN_SPEC.md's Ride
// Dashboard section. Implemented as a single lv_obj with a custom
// LV_EVENT_DRAW_MAIN callback (drawing ~56 small arc segments per frame
// with lv_draw_arc) rather than 100 individual lv_arc child widgets --
// cheaper to create/update and matches how the original SVG masks a single
// dashed circle to a 200 degree span.
//
// Geometry derivation (see this project's design handoff HTML,
// design/design_handoff_ridedial/RideDial.dc.html, which is the literal
// source docs/DESIGN_SPEC.md was distilled from):
//   - Full circle divided into TICK_COUNT=100 units of TICK_ANGLE_DEG=3.6
//     degrees each (SVG pathLength="100" on a 360-degree circle).
//   - The visible arc span starts at ARC_START_DEG=170 (LVGL's angle
//     convention, 0=3 o'clock clockwise-positive, matches SVG exactly) and
//     extends ARC_SPAN_DEG=200 clockwise -- i.e. only tick indices whose
//     offset from ARC_START_DEG is < 200 are drawn (~56 of the 100).
//   - Each tick's stroke is 0.42 of its 3.6-degree unit (dash pattern
//     ".42 .58"); track color for offset >= fillDeg, zone color otherwise,
//     where fillDeg = min(200, speed/maxSpeed * 200).
#pragma once

#include <lvgl.h>

namespace rd::ui::widgets {

class SpeedRing {
public:
    // Creates the ring's backing lv_obj as a 412x412 transparent-background
    // object positioned at (0,0) within `parent` (the dashboard screen
    // root, itself 412x412) so widget-local coords == the 206,206-centered
    // SVG coords docs/DESIGN_SPEC.md uses.
    void create(lv_obj_t* parent);

    // `speedKmh` / `maxSpeedKmh` drive the fill length (updates instantly,
    // every call -- "Ring fill updates on every sensor tick" per
    // docs/DESIGN_SPEC.md). `zoneColor` drives the fill color, which cross-
    // fades over 800ms via an internal lv_anim_t when it changes (matches
    // "Speed zone coloring ... animate color together over ~0.8s on zone
    // change").
    void setSpeed(float speedKmh, float maxSpeedKmh, lv_color_t zoneColor);

    lv_obj_t* obj() const { return obj_; }

private:
    lv_obj_t* obj_ = nullptr;

    float fillDeg_ = 0.0f;

    lv_color_t colorFrom_ = lv_color_hex(0x4cc38a);
    lv_color_t colorTo_ = lv_color_hex(0x4cc38a);
    uint8_t colorBlend_ = 255;  // 0 = fully colorFrom_, 255 = fully colorTo_
    lv_anim_t colorAnim_{};

    static void drawEventCb(lv_event_t* e);
    static void colorAnimExecCb(void* var, int32_t value);

    lv_color_t currentZoneColor() const;
};

}  // namespace rd::ui::widgets
