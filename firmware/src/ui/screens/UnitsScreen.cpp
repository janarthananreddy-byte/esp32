#include "UnitsScreen.h"

#include "../theme/Theme.h"
#include "../theme/fonts/ridedial_fonts.h"
#include "../widgets/ListRow.h"

namespace rd::ui::screens::units {

Handles create() {
    Handles h;
    h.screen = lv_obj_create(nullptr);
    lv_obj_remove_style_all(h.screen);
    lv_obj_add_style(h.screen, &rd::ui::theme::styles().screenBg, LV_STATE_DEFAULT);
    lv_obj_set_size(h.screen, 412, 412);
    lv_obj_clear_flag(h.screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* title = lv_label_create(h.screen);
    lv_label_set_text(title, "UNITS");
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

    lv_obj_t* list = lv_obj_create(h.screen);
    lv_obj_remove_style_all(list);
    lv_obj_set_width(list, 412 - 76 * 2);
    lv_obj_set_height(list, LV_SIZE_CONTENT);
    lv_obj_clear_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list, 8, LV_STATE_DEFAULT);
    lv_obj_center(list);

    rd::ui::widgets::ListRowHandle metric =
        rd::ui::widgets::createListRow(list, "Metric (km, km/h)", "", rd::ui::theme::accentColor(), 15);
    rd::ui::widgets::ListRowHandle imperial =
        rd::ui::widgets::createListRow(list, "Imperial (mi, mph)", "", rd::ui::theme::accentColor(), 15);
    h.metricRow = metric.row;
    h.imperialRow = imperial.row;
    h.metricCheck = metric.valueLabel;
    h.imperialCheck = imperial.valueLabel;

    h.group = lv_group_create();
    lv_group_add_obj(h.group, h.backRow);
    lv_group_add_obj(h.group, h.metricRow);
    lv_group_add_obj(h.group, h.imperialRow);

    return h;
}

void setSelected(const Handles& h, rd::ride::UnitSystem units) {
    const bool metric = units == rd::ride::UnitSystem::Metric;
    lv_label_set_text(h.metricCheck, metric ? LV_SYMBOL_OK : "");
    lv_label_set_text(h.imperialCheck, metric ? "" : LV_SYMBOL_OK);
}

void setSelectCallback(const Handles& h, void (*cb)(rd::ride::UnitSystem)) {
    lv_obj_add_event_cb(
        h.metricRow,
        [](lv_event_t* e) {
            auto* fn = reinterpret_cast<void (*)(rd::ride::UnitSystem)>(lv_event_get_user_data(e));
            if (fn) fn(rd::ride::UnitSystem::Metric);
        },
        LV_EVENT_CLICKED, reinterpret_cast<void*>(cb));
    lv_obj_add_event_cb(
        h.imperialRow,
        [](lv_event_t* e) {
            auto* fn = reinterpret_cast<void (*)(rd::ride::UnitSystem)>(lv_event_get_user_data(e));
            if (fn) fn(rd::ride::UnitSystem::Imperial);
        },
        LV_EVENT_CLICKED, reinterpret_cast<void*>(cb));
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

}  // namespace rd::ui::screens::units
