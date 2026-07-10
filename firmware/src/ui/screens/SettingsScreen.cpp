#include "SettingsScreen.h"

#include <cstdio>

#include "../../../include/config.h"
#include "../theme/Theme.h"
#include "../theme/fonts/ridedial_fonts.h"
#include "../widgets/Icons.h"
#include "../widgets/ListRow.h"

namespace rd::ui::screens::settings {

Handles create() {
    Handles h;
    h.screen = lv_obj_create(nullptr);
    lv_obj_remove_style_all(h.screen);
    lv_obj_add_style(h.screen, &rd::ui::theme::styles().screenBg, LV_STATE_DEFAULT);
    lv_obj_set_size(h.screen, 412, 412);
    lv_obj_clear_flag(h.screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* title = lv_label_create(h.screen);
    lv_label_set_text(title, "SETTINGS");
    lv_obj_set_style_text_font(title, &rd_font_archivo_600_13, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(title, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY), LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(title, 4, LV_STATE_DEFAULT);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 44);

    lv_obj_t* list = lv_obj_create(h.screen);
    lv_obj_remove_style_all(list);
    lv_obj_set_width(list, 412 - 76 * 2);
    lv_obj_set_height(list, LV_SIZE_CONTENT);
    lv_obj_clear_flag(list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list, 8, LV_STATE_DEFAULT);
    lv_obj_align(list, LV_ALIGN_TOP_MID, 0, 86);

    h.group = lv_group_create();

    auto makeRow = [&](RowIndex idx, const char* name) {
        rd::ui::widgets::ListRowHandle row =
            rd::ui::widgets::createListRow(list, name, "", rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY), 15);
        lv_obj_set_style_text_font(row.nameLabel, &rd_font_archivo_600_15, LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(row.valueLabel, &rd_font_archivo_600_12, LV_STATE_DEFAULT);
        h.rows[idx] = row.row;
        h.rowValues[idx] = row.valueLabel;
        lv_group_add_obj(h.group, row.row);
        return row.leadingSlot;
    };

    lv_obj_t* btIconSlot = makeRow(ROW_BLUETOOTH, "Bluetooth");
    rd::ui::widgets::icons::bluetooth(btIconSlot, 15, rd::ui::theme::hex(rd::ui::theme::color::BLUETOOTH_BLUE));

    lv_obj_t* brightnessSlot = makeRow(ROW_BRIGHTNESS, "Brightness");
    rd::ui::widgets::icons::brightnessDial(brightnessSlot, 15, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY));

    lv_obj_t* unitsSlot = makeRow(ROW_UNITS, "Units");
    lv_obj_t* kmBadge = lv_label_create(unitsSlot);
    lv_label_set_text(kmBadge, "KM");
    lv_obj_set_style_text_font(kmBadge, &rd_font_barlow_700_13, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(kmBadge, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY), LV_STATE_DEFAULT);
    lv_obj_center(kmBadge);

    lv_obj_t* moonSlot = makeRow(ROW_NIGHT_MODE, "Night mode");
    rd::ui::widgets::icons::moon(moonSlot, 15, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY),
                                  rd::ui::theme::hex(rd::ui::theme::color::CARD_SURFACE));

    lv_obj_t* footer = lv_label_create(h.screen);
    char footerBuf[48];
    std::snprintf(footerBuf, sizeof(footerBuf), "v%s · RIDEDIAL", fw::VERSION);
    lv_label_set_text(footer, footerBuf);
    lv_obj_set_style_text_font(footer, &rd_font_archivo_600_11, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(footer, rd::ui::theme::hex(rd::ui::theme::color::TEXT_TERTIARY), LV_STATE_DEFAULT);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, -40);

    return h;
}

void update(const Handles& h, const rd::ble::codec::SettingsData& settings) {
    using rd::ble::codec::NightMode;

    lv_label_set_text(h.rowValues[ROW_BLUETOOTH], settings.bluetoothEnabled ? "ON" : "OFF");
    lv_obj_set_style_text_color(h.rowValues[ROW_BLUETOOTH],
                                 settings.bluetoothEnabled ? rd::ui::theme::accentColor()
                                                            : rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY),
                                 LV_STATE_DEFAULT);

    char brightnessBuf[8];
    std::snprintf(brightnessBuf, sizeof(brightnessBuf), "%d%%", settings.brightness);
    lv_label_set_text(h.rowValues[ROW_BRIGHTNESS], brightnessBuf);

    lv_label_set_text(h.rowValues[ROW_UNITS],
                       settings.units == rd::ride::UnitSystem::Metric ? "METRIC" : "IMPERIAL");

    const char* nightModeStr =
        settings.nightMode == NightMode::Auto ? "AUTO" : (settings.nightMode == NightMode::On ? "ON" : "OFF");
    lv_label_set_text(h.rowValues[ROW_NIGHT_MODE], nightModeStr);
}

void setRowCallback(const Handles& h, void (*cb)(int rowIndex)) {
    struct RowCtx {
        void (*cb)(int);
        int index;
    };
    for (int i = 0; i < ROW_COUNT; i++) {
        auto* ctx = new RowCtx{cb, i};
        lv_obj_add_event_cb(
            h.rows[i],
            [](lv_event_t* e) {
                auto* c = static_cast<RowCtx*>(lv_event_get_user_data(e));
                if (c && c->cb) c->cb(c->index);
            },
            LV_EVENT_CLICKED, ctx);
        lv_obj_add_event_cb(
            h.rows[i], [](lv_event_t* e) { delete static_cast<RowCtx*>(lv_event_get_user_data(e)); },
            LV_EVENT_DELETE, ctx);
    }
}

}  // namespace rd::ui::screens::settings
