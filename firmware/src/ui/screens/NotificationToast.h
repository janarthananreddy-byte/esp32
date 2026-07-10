// Notification toast — surfaces phone notifications (docs/BLE_PROTOCOL.md
// §3.8) briefly on top of whatever screen is active, via lv_layer_top().
// Not given a pixel-accurate spec in docs/DESIGN_SPEC.md; this is a
// firmware-side interpretation using the shared token/typography system.
#pragma once

#include <lvgl.h>

#include "../../bluetooth/codecs/NotificationCodec.h"

namespace rd::ui::screens::notificationtoast {

struct Handles {
    lv_obj_t* toast = nullptr;
    lv_obj_t* titleLabel = nullptr;
    lv_obj_t* bodyLabel = nullptr;
};

Handles create();

// Shows the toast for `durationMs` (default 4000ms), auto-hiding via an
// internal one-shot lv_timer_t.
void show(const Handles& h, const rd::ble::codec::NotificationPayload& payload, uint32_t durationMs = 4000);

}  // namespace rd::ui::screens::notificationtoast
