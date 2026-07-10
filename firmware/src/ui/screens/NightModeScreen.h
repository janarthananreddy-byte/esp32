// Night Mode subscreen — opened from Settings row 4 ("night-mode cycle"
// per docs/DESIGN_SPEC.md #4). Not individually pixel-specced by
// DESIGN_SPEC.md; follows the shared token/list-row system.
#pragma once

#include <lvgl.h>

#include "../../bluetooth/codecs/SettingsCodec.h"

namespace rd::ui::screens::nightmode {

struct Handles {
    lv_obj_t* screen = nullptr;
    lv_obj_t* backRow = nullptr;
    lv_obj_t* rows[3] = {};       // Auto, On, Off
    lv_obj_t* checks[3] = {};
    lv_group_t* group = nullptr;
};

Handles create();
void setSelected(const Handles& h, rd::ble::codec::NightMode mode);
void setSelectCallback(const Handles& h, void (*cb)(rd::ble::codec::NightMode));
void setBackCallback(const Handles& h, void (*cb)());

}  // namespace rd::ui::screens::nightmode
