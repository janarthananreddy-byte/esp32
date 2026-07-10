// Bluetooth Pairing screen — docs/DESIGN_SPEC.md #5.
#pragma once

#include <lvgl.h>

#include <cstddef>

#include "../ui_manager.h"  // DeviceRow, DeviceConnState

namespace rd::ui::screens::bluetooth {

constexpr size_t MAX_DEVICE_ROWS = 6;

struct Handles {
    lv_obj_t* screen = nullptr;
    lv_obj_t* iconChip = nullptr;
    lv_obj_t* halo = nullptr;
    lv_obj_t* statusLine = nullptr;
    lv_obj_t* list = nullptr;
    lv_obj_t* rows[MAX_DEVICE_ROWS] = {};
    lv_obj_t* rowDots[MAX_DEVICE_ROWS] = {};
    lv_obj_t* rowNames[MAX_DEVICE_ROWS] = {};
    lv_obj_t* rowStates[MAX_DEVICE_ROWS] = {};
    size_t activeRowCount = 0;
    lv_group_t* group = nullptr;
    bool haloActive = false;
};

Handles create();

void update(Handles& h, const rd::ui::DeviceRow* rows, size_t count, bool scanning,
            const char* connectingName);

void setRowCallback(const Handles& h, void (*tapCb)(int rowIndex), void (*forgetCb)(int rowIndex));

}  // namespace rd::ui::screens::bluetooth
