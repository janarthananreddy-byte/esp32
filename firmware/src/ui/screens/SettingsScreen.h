// Settings Menu screen — docs/DESIGN_SPEC.md #4.
#pragma once

#include <lvgl.h>

#include "../../bluetooth/codecs/SettingsCodec.h"

namespace rd::ui::screens::settings {

enum RowIndex { ROW_BLUETOOTH = 0, ROW_BRIGHTNESS = 1, ROW_UNITS = 2, ROW_NIGHT_MODE = 3, ROW_COUNT = 4 };

struct Handles {
    lv_obj_t* screen = nullptr;
    lv_obj_t* rows[ROW_COUNT] = {};
    lv_obj_t* rowValues[ROW_COUNT] = {};
    lv_group_t* group = nullptr;
};

Handles create();

void update(const Handles& h, const rd::ble::codec::SettingsData& settings);

// `cb(rowIndex)` fires on LV_EVENT_CLICKED for any row (encoder click on
// the LVGL-focused row -- see display/InputDriver.h).
void setRowCallback(const Handles& h, void (*cb)(int rowIndex));

}  // namespace rd::ui::screens::settings
