// Small reusable pieces: a plain colored status dot (BT connection state,
// docs/DESIGN_SPEC.md #5), and the pulsing-halo / pulsing-dot animation
// primitives reused across Boot (#1), Start (#2), and Bluetooth (#5)
// screens.
#pragma once

#include <lvgl.h>

namespace rd::ui::widgets {

// A simple filled circle, radius = size/2. Used for the 8px BT list status
// dots and similar indicators.
lv_obj_t* createDot(lv_obj_t* parent, int32_t sizePx, lv_color_t color);
void setDotColor(lv_obj_t* dot, lv_color_t color);

// "rd-pulse" keyframe from the design reference: scale 1 -> 1.9, opacity
// .5 -> 0, ease-out, repeating every `periodMs`. Used for the Start button
// halo (1800ms) and the BT icon-chip halo while scanning/connecting
// (1600ms). Starts two synchronized lv_anim_t (zoom + opacity) on `obj`.
void startPulseHalo(lv_obj_t* obj, uint32_t periodMs);
void stopPulseHalo(lv_obj_t* obj);

// "rd-dots" keyframe: opacity 0.2 -> 1.0 -> 0.2 over `periodMs` (1200ms on
// the Boot screen), starting `delayMs` after the animation is armed so
// multiple dots can be staggered (0/200/400ms per docs/DESIGN_SPEC.md #1).
void startDotPulse(lv_obj_t* obj, uint32_t periodMs, uint32_t delayMs);

}  // namespace rd::ui::widgets
