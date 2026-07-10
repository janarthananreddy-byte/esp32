// Reusable list row: `#141518` card, 14px radius, 13/16px padding, an
// optional leading icon/dot slot + name label (flex-grow) + right-aligned
// value label -- the shared row style used by both Settings (docs/
// DESIGN_SPEC.md #4) and Bluetooth Pairing (#5) screens.
#pragma once

#include <lvgl.h>

namespace rd::ui::widgets {

struct ListRowHandle {
    lv_obj_t* row = nullptr;
    lv_obj_t* leadingSlot = nullptr;  // empty 15x15 (or 8x8 for BT dots) container; caller fills it
    lv_obj_t* nameLabel = nullptr;
    lv_obj_t* valueLabel = nullptr;
};

// `leadingSizePx` is 15 for Settings icon rows, 8 for BT status-dot rows
// (docs/DESIGN_SPEC.md: "8px status dot" vs "icon (~15px)").
ListRowHandle createListRow(lv_obj_t* parent, const char* name, const char* value,
                             lv_color_t valueColor, int32_t leadingSizePx = 15);

void setRowValue(const ListRowHandle& row, const char* value, lv_color_t color);
void setRowName(const ListRowHandle& row, const char* name);

}  // namespace rd::ui::widgets
