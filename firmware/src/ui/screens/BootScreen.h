// Boot / Loading screen — docs/DESIGN_SPEC.md #1.
#pragma once

#include <lvgl.h>

namespace rd::ui::screens::boot {

// Builds the screen (parent = NULL, a standalone LVGL "screen" object) and
// arms its animations (spinner rotation + staggered dot pulses), which run
// continuously for as long as the screen exists -- harmless once it's not
// loaded since LVGL skips invisible-screen rendering.
lv_obj_t* create();

}  // namespace rd::ui::screens::boot
