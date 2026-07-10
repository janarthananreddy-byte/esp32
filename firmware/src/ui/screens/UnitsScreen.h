// Units subscreen — opened from Settings row 3 ("units toggle" per
// docs/DESIGN_SPEC.md #4). Not individually pixel-specced by
// DESIGN_SPEC.md; follows the shared token/list-row system.
#pragma once

#include <lvgl.h>

#include "../../ride/RideTypes.h"

namespace rd::ui::screens::units {

struct Handles {
    lv_obj_t* screen = nullptr;
    lv_obj_t* backRow = nullptr;
    lv_obj_t* metricRow = nullptr;
    lv_obj_t* imperialRow = nullptr;
    lv_obj_t* metricCheck = nullptr;
    lv_obj_t* imperialCheck = nullptr;
    lv_group_t* group = nullptr;
};

Handles create();
void setSelected(const Handles& h, rd::ride::UnitSystem units);
void setSelectCallback(const Handles& h, void (*cb)(rd::ride::UnitSystem));
void setBackCallback(const Handles& h, void (*cb)());

}  // namespace rd::ui::screens::units
