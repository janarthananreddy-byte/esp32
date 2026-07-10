// Navigation overlay — renders turn-by-turn state from
// docs/BLE_PROTOCOL.md §3.5 on top of whatever screen is currently active
// (via lv_layer_top(), LVGL's always-on-top system layer). Not given a
// pixel-accurate spec in docs/DESIGN_SPEC.md (only the BLE payload shape
// is documented); this is a firmware-side interpretation using the shared
// token/typography system -- a compact banner docked to the top of the
// round display, tall enough to clear the status row on the Dashboard.
#pragma once

#include <lvgl.h>

#include "../../bluetooth/codecs/NavigationCodec.h"

namespace rd::ui::screens::navoverlay {

struct Handles {
    lv_obj_t* banner = nullptr;
    lv_obj_t* turnLabel = nullptr;
    lv_obj_t* streetLabel = nullptr;
    lv_obj_t* etaLabel = nullptr;
};

Handles create();
void update(const Handles& h, const rd::ble::codec::NavState& nav);

}  // namespace rd::ui::screens::navoverlay
