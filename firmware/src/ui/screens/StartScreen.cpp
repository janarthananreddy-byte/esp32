#include "StartScreen.h"

#include <cstdio>

#include "../theme/Theme.h"
#include "../theme/fonts/ridedial_fonts.h"
#include "../widgets/Icons.h"
#include "../widgets/StatusChip.h"

namespace rd::ui::screens::start {

Handles create() {
    Handles h;
    h.screen = lv_obj_create(nullptr);
    lv_obj_remove_style_all(h.screen);
    lv_obj_add_style(h.screen, &rd::ui::theme::styles().screenBg, LV_STATE_DEFAULT);
    lv_obj_set_size(h.screen, 412, 412);
    lv_obj_clear_flag(h.screen, LV_OBJ_FLAG_SCROLLABLE);

    // Clock, top 52px.
    h.clockLabel = lv_label_create(h.screen);
    lv_label_set_text(h.clockLabel, "--:--");
    lv_obj_set_style_text_font(h.clockLabel, &rd_font_barlow_700_34, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.clockLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY),
                                 LV_STATE_DEFAULT);
    lv_obj_align(h.clockLabel, LV_ALIGN_TOP_MID, 0, 52);

    // Status row, top 96px: BT icon + temp.
    lv_obj_t* statusRow = lv_obj_create(h.screen);
    lv_obj_remove_style_all(statusRow);
    lv_obj_set_size(statusRow, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_clear_flag(statusRow, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(statusRow, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(statusRow, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(statusRow, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(statusRow, 9, LV_STATE_DEFAULT);
    lv_obj_align(statusRow, LV_ALIGN_TOP_MID, 0, 96);

    rd::ui::widgets::icons::bluetooth(statusRow, 13, rd::ui::theme::hex(rd::ui::theme::color::BLUETOOTH_BLUE));

    h.tempLabel = lv_label_create(statusRow);
    lv_label_set_text(h.tempLabel, "--°");
    lv_obj_set_style_text_font(h.tempLabel, &rd_font_archivo_600_13, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.tempLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY),
                                 LV_STATE_DEFAULT);

    // Center 150px start button, halo behind it.
    lv_obj_t* halo = lv_obj_create(h.screen);
    lv_obj_remove_style_all(halo);
    lv_obj_set_size(halo, 150, 150);
    lv_obj_set_style_radius(halo, LV_RADIUS_CIRCLE, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(halo, rd::ui::theme::accentColor(), LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(halo, LV_OPA_50, LV_STATE_DEFAULT);
    lv_obj_center(halo);
    lv_obj_clear_flag(halo, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(halo, LV_OBJ_FLAG_CLICKABLE);
    rd::ui::widgets::startPulseHalo(halo, 1800);

    h.button = lv_obj_create(h.screen);
    lv_obj_remove_style_all(h.button);
    lv_obj_set_size(h.button, 150, 150);
    lv_obj_set_style_radius(h.button, LV_RADIUS_CIRCLE, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(h.button, rd::ui::theme::accentColor(), LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(h.button, rd::ui::theme::accentColorPressed(), LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(h.button, LV_OPA_COVER, LV_STATE_DEFAULT);
    lv_obj_center(h.button);
    lv_obj_add_flag(h.button, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(h.button, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* triangle = rd::ui::widgets::icons::playTriangle(
        h.button, 46, 52, rd::ui::theme::hex(rd::ui::theme::color::BACKGROUND));
    lv_obj_align(triangle, LV_ALIGN_CENTER, 8, 0);  // apex offset +8px right of center

    // "START RIDE", bottom 78px.
    lv_obj_t* startLabel = lv_label_create(h.screen);
    lv_label_set_text(startLabel, "START RIDE");
    lv_obj_set_style_text_font(startLabel, &rd_font_archivo_600_13, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(startLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY),
                                 LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(startLabel, 4, LV_STATE_DEFAULT);
    lv_obj_align(startLabel, LV_ALIGN_BOTTOM_MID, 0, -78);

    // "LAST ...", bottom 44px.
    h.lastSummaryLabel = lv_label_create(h.screen);
    lv_label_set_text(h.lastSummaryLabel, "");
    lv_obj_set_style_text_font(h.lastSummaryLabel, &rd_font_archivo_600_11, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.lastSummaryLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_TERTIARY),
                                 LV_STATE_DEFAULT);
    lv_obj_align(h.lastSummaryLabel, LV_ALIGN_BOTTOM_MID, 0, -44);

    h.group = lv_group_create();
    lv_group_add_obj(h.group, h.button);

    return h;
}

void setClock(const Handles& h, int hour24, int minute) {
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", hour24, minute);
    lv_label_set_text(h.clockLabel, buf);
}

void setTemp(const Handles& h, int temperature, bool imperial) {
    char buf[12];
    std::snprintf(buf, sizeof(buf), "%d°%s", temperature, imperial ? "F" : "C");
    lv_label_set_text(h.tempLabel, buf);
}

void setLastRideSummary(const Handles& h, bool hasData, float distance, float avgSpeed,
                         rd::ride::UnitSystem units) {
    if (!hasData) {
        lv_label_set_text(h.lastSummaryLabel, "");
        return;
    }
    const char* distUnit = units == rd::ride::UnitSystem::Metric ? "KM" : "MI";
    char buf[48];
    std::snprintf(buf, sizeof(buf), "LAST · %.2f %s · %.1f AVG", distance, distUnit, avgSpeed);
    lv_label_set_text(h.lastSummaryLabel, buf);
}

void setStartCallback(const Handles& h, void (*cb)()) {
    lv_obj_add_event_cb(
        h.button,
        [](lv_event_t* e) {
            auto* fn = reinterpret_cast<void (*)()>(lv_event_get_user_data(e));
            if (fn) fn();
        },
        LV_EVENT_CLICKED, reinterpret_cast<void*>(cb));
}

}  // namespace rd::ui::screens::start
