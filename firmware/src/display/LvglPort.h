// LvglPort — LVGL v9 port glue: display registration (flush callback,
// draw buffers in PSRAM), tick source, and the encoder input device (see
// InputDriver.h for why encoder-type, not pointer/touch).
//
// Only ever call LVGL APIs from lvglTask (docs/ARCHITECTURE.md
// "Concurrency" rule) -- LvglPort::pump() is the only entry point other
// tasks should never call directly; they post to a queue instead (see
// main.cpp).
#pragma once

#include <lvgl.h>

#include "DisplayDriver.h"
#include "InputDriver.h"

namespace rd::display {

class LvglPort {
public:
    // Initializes LVGL, allocates draw buffers (PSRAM, see
    // BOARD_HAS_PSRAM in platformio.ini), registers the display + encoder
    // indev. Call once from lvglTask before entering its loop, after
    // DisplayDriver::begin() and InputDriver::begin().
    void begin(DisplayDriver& panel, InputDriver& input);

    // Advances the LVGL tick and pumps timers/animations/rendering. Call
    // in a tight ~16ms loop from lvglTask.
    void pump(uint32_t nowMs);

    // The group the encoder indev currently drives; ui_manager reassigns
    // this on every screen change so encoder clicks/turns target the
    // active screen's focusable rows.
    void setActiveGroup(lv_group_t* group);

private:
    DisplayDriver* panel_ = nullptr;
    InputDriver* input_ = nullptr;
    lv_display_t* display_ = nullptr;
    lv_indev_t* encoderIndev_ = nullptr;
    uint32_t lastTickMs_ = 0;

    static void flushCb(lv_display_t* disp, const lv_area_t* area, uint8_t* pxMap);
    static void encoderReadCb(lv_indev_t* indev, lv_indev_data_t* data);
};

}  // namespace rd::display
