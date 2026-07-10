// Brightness subscreen — opened from Settings row 2 (docs/DESIGN_SPEC.md
// #4: "brightness slider"). DESIGN_SPEC.md does not give this subscreen a
// pixel-accurate layout (only the parent Settings row is specced); this
// implementation follows the same token/typography system as the rest of
// the app and is a reasonable firmware-side interpretation, not a literal
// spec transcription.
#pragma once

#include <lvgl.h>

namespace rd::ui::screens::brightness {

struct Handles {
    lv_obj_t* screen = nullptr;
    lv_obj_t* backRow = nullptr;
    lv_obj_t* slider = nullptr;
    lv_obj_t* valueLabel = nullptr;
    lv_group_t* group = nullptr;
};

Handles create();
void setValue(const Handles& h, uint8_t pct);

// Fires with the new 0-100 value on every slider move (LV_EVENT_VALUE_CHANGED).
void setChangedCallback(const Handles& h, void (*cb)(uint8_t pct));
void setBackCallback(const Handles& h, void (*cb)());

}  // namespace rd::ui::screens::brightness
