// Start Ride screen — docs/DESIGN_SPEC.md #2.
#pragma once

#include <lvgl.h>

#include "../../ride/RideTypes.h"

namespace rd::ui::screens::start {

struct Handles {
    lv_obj_t* screen = nullptr;
    lv_obj_t* clockLabel = nullptr;
    lv_obj_t* tempLabel = nullptr;
    lv_obj_t* button = nullptr;
    lv_obj_t* lastSummaryLabel = nullptr;
    lv_group_t* group = nullptr;
};

Handles create();

void setClock(const Handles& h, int hour24, int minute);
void setTemp(const Handles& h, int temperature, bool imperial);
void setLastRideSummary(const Handles& h, bool hasData, float distance, float avgSpeed,
                         rd::ride::UnitSystem units);

// Wires the button's LV_EVENT_CLICKED (encoder click, per display/
// InputDriver.h) to `cb`.
void setStartCallback(const Handles& h, void (*cb)());

}  // namespace rd::ui::screens::start
