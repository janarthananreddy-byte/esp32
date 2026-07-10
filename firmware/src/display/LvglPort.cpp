#include "LvglPort.h"

#include <esp_heap_caps.h>

#include "../../include/config.h"
#include "../utils/Logger.h"

namespace rd::display {

namespace {
// Two partial-render buffers, each 1/4 of the screen height -- balances
// PSRAM usage against flush-call frequency. RGB565 (2 bytes/px) to match
// DisplayDriver's panel color format.
constexpr size_t kBufPixels = display::WIDTH * (display::HEIGHT / 4);
}  // namespace

void LvglPort::begin(DisplayDriver& panel, InputDriver& input) {
    panel_ = &panel;
    input_ = &input;

    lv_init();

    static uint8_t* buf1 = static_cast<uint8_t*>(
        heap_caps_malloc(kBufPixels * sizeof(lv_color16_t), MALLOC_CAP_SPIRAM));
    static uint8_t* buf2 = static_cast<uint8_t*>(
        heap_caps_malloc(kBufPixels * sizeof(lv_color16_t), MALLOC_CAP_SPIRAM));
    if (!buf1 || !buf2) {
        RD_LOGE("LvglPort", "failed to allocate LVGL draw buffers in PSRAM");
    }

    display_ = lv_display_create(display::WIDTH, display::HEIGHT);
    lv_display_set_color_format(display_, LV_COLOR_FORMAT_RGB565);
    lv_display_set_flush_cb(display_, flushCb);
    lv_display_set_buffers(display_, buf1, buf2, kBufPixels * sizeof(lv_color16_t),
                            LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_user_data(display_, this);

    encoderIndev_ = lv_indev_create();
    lv_indev_set_type(encoderIndev_, LV_INDEV_TYPE_ENCODER);
    lv_indev_set_read_cb(encoderIndev_, encoderReadCb);
    lv_indev_set_user_data(encoderIndev_, this);

    lastTickMs_ = millis();
}

void LvglPort::setActiveGroup(lv_group_t* group) {
    if (encoderIndev_) lv_indev_set_group(encoderIndev_, group);
}

void LvglPort::pump(uint32_t nowMs) {
    lv_tick_inc(nowMs - lastTickMs_);
    lastTickMs_ = nowMs;
    lv_timer_handler();
}

void LvglPort::flushCb(lv_display_t* disp, const lv_area_t* area, uint8_t* pxMap) {
    auto* self = static_cast<LvglPort*>(lv_display_get_user_data(disp));
    if (self && self->panel_) {
        self->panel_->drawBitmap(area->x1, area->y1, area->x2 + 1, area->y2 + 1, pxMap);
    }
    lv_display_flush_ready(disp);
}

void LvglPort::encoderReadCb(lv_indev_t* indev, lv_indev_data_t* data) {
    auto* self = static_cast<LvglPort*>(lv_indev_get_user_data(indev));
    if (!self || !self->input_) return;

    data->enc_diff = self->input_->consumeEncoderDiff();
    data->state = self->input_->isButtonPressed() ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

}  // namespace rd::display
