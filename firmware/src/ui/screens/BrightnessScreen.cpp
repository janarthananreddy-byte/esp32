#include "BrightnessScreen.h"

#include <cstdio>

#include "../theme/Theme.h"
#include "../theme/fonts/ridedial_fonts.h"

namespace rd::ui::screens::brightness {

Handles create() {
    Handles h;
    h.screen = lv_obj_create(nullptr);
    lv_obj_remove_style_all(h.screen);
    lv_obj_add_style(h.screen, &rd::ui::theme::styles().screenBg, LV_STATE_DEFAULT);
    lv_obj_set_size(h.screen, 412, 412);
    lv_obj_clear_flag(h.screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* title = lv_label_create(h.screen);
    lv_label_set_text(title, "BRIGHTNESS");
    lv_obj_set_style_text_font(title, &rd_font_archivo_600_13, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(title, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY), LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(title, 4, LV_STATE_DEFAULT);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 44);

    h.backRow = lv_label_create(h.screen);
    lv_label_set_text(h.backRow, LV_SYMBOL_LEFT " BACK");
    lv_obj_set_style_text_font(h.backRow, &rd_font_archivo_600_12, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.backRow, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY), LV_STATE_DEFAULT);
    lv_obj_add_flag(h.backRow, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(h.backRow, LV_ALIGN_TOP_LEFT, 30, 44);

    h.valueLabel = lv_label_create(h.screen);
    lv_label_set_text(h.valueLabel, "80%");
    lv_obj_set_style_text_font(h.valueLabel, &rd_font_barlow_700_64, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.valueLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY), LV_STATE_DEFAULT);
    lv_obj_align(h.valueLabel, LV_ALIGN_CENTER, 0, -30);

    h.slider = lv_slider_create(h.screen);
    lv_obj_set_size(h.slider, 260, 12);
    lv_obj_align(h.slider, LV_ALIGN_CENTER, 0, 40);
    lv_slider_set_range(h.slider, 5, 100);  // never allow the panel to go fully black via this slider
    lv_slider_set_value(h.slider, 80, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(h.slider, rd::ui::theme::hex(rd::ui::theme::color::TRACK_SURFACE), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(h.slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(h.slider, rd::ui::theme::accentColor(), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(h.slider, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(h.slider, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY), LV_PART_KNOB);

    h.group = lv_group_create();
    lv_group_add_obj(h.group, h.backRow);
    lv_group_add_obj(h.group, h.slider);

    return h;
}

void setValue(const Handles& h, uint8_t pct) {
    lv_slider_set_value(h.slider, pct, LV_ANIM_OFF);
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%d%%", pct);
    lv_label_set_text(h.valueLabel, buf);
}

void setChangedCallback(const Handles& h, void (*cb)(uint8_t pct)) {
    // Caller's `cb` is responsible for both persisting the new value (via
    // settings/SettingsManager) and reflecting it back to this screen's
    // label via setValue() -- kept separate so this widget doesn't need to
    // know about SettingsManager.
    lv_obj_add_event_cb(
        h.slider,
        [](lv_event_t* e) {
            auto* fn = reinterpret_cast<void (*)(uint8_t)>(lv_event_get_user_data(e));
            lv_obj_t* slider = lv_event_get_target_obj(e);
            const uint8_t v = static_cast<uint8_t>(lv_slider_get_value(slider));
            if (fn) fn(v);
        },
        LV_EVENT_VALUE_CHANGED, reinterpret_cast<void*>(cb));
}

void setBackCallback(const Handles& h, void (*cb)()) {
    lv_obj_add_event_cb(
        h.backRow,
        [](lv_event_t* e) {
            auto* fn = reinterpret_cast<void (*)()>(lv_event_get_user_data(e));
            if (fn) fn();
        },
        LV_EVENT_CLICKED, reinterpret_cast<void*>(cb));
}

}  // namespace rd::ui::screens::brightness
