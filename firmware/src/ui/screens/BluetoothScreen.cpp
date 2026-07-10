#include "BluetoothScreen.h"

#include <cstdio>
#include <cstring>

#include "../theme/Theme.h"
#include "../theme/fonts/ridedial_fonts.h"
#include "../widgets/Icons.h"
#include "../widgets/ListRow.h"
#include "../widgets/StatusChip.h"

namespace rd::ui::screens::bluetooth {

Handles create() {
    Handles h;
    h.screen = lv_obj_create(nullptr);
    lv_obj_remove_style_all(h.screen);
    lv_obj_add_style(h.screen, &rd::ui::theme::styles().screenBg, LV_STATE_DEFAULT);
    lv_obj_set_size(h.screen, 412, 412);
    lv_obj_clear_flag(h.screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* title = lv_label_create(h.screen);
    lv_label_set_text(title, "BLUETOOTH");
    lv_obj_set_style_text_font(title, &rd_font_archivo_600_13, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(title, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY), LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(title, 4, LV_STATE_DEFAULT);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 44);

    // 54px icon chip, top 76px, with a pulsing halo while scanning/connecting.
    h.halo = lv_obj_create(h.screen);
    lv_obj_remove_style_all(h.halo);
    lv_obj_set_size(h.halo, 54, 54);
    lv_obj_set_style_radius(h.halo, LV_RADIUS_CIRCLE, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(h.halo, rd::ui::theme::hex(rd::ui::theme::color::BLUETOOTH_BLUE), LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(h.halo, LV_OPA_40, LV_STATE_DEFAULT);
    lv_obj_clear_flag(h.halo, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(h.halo, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(h.halo, LV_ALIGN_TOP_MID, 0, 76);
    lv_obj_add_flag(h.halo, LV_OBJ_FLAG_HIDDEN);  // shown only while scanning/connecting

    h.iconChip = lv_obj_create(h.screen);
    lv_obj_remove_style_all(h.iconChip);
    lv_obj_set_size(h.iconChip, 54, 54);
    lv_obj_set_style_radius(h.iconChip, LV_RADIUS_CIRCLE, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(h.iconChip, rd::ui::theme::hex(rd::ui::theme::color::BT_ICON_BG), LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(h.iconChip, LV_OPA_COVER, LV_STATE_DEFAULT);
    lv_obj_clear_flag(h.iconChip, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(h.iconChip, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(h.iconChip, LV_ALIGN_TOP_MID, 0, 76);
    lv_obj_t* btIcon = rd::ui::widgets::icons::bluetooth(h.iconChip, 18, rd::ui::theme::hex(rd::ui::theme::color::BLUETOOTH_BLUE));
    lv_obj_center(btIcon);

    h.statusLine = lv_label_create(h.screen);
    lv_label_set_text(h.statusLine, "Scanning for devices");
    lv_obj_set_style_text_font(h.statusLine, &rd_font_archivo_600_12, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.statusLine, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY), LV_STATE_DEFAULT);
    lv_obj_align(h.statusLine, LV_ALIGN_TOP_MID, 0, 142);

    h.list = lv_obj_create(h.screen);
    lv_obj_remove_style_all(h.list);
    lv_obj_set_width(h.list, 412 - 84 * 2);
    lv_obj_set_height(h.list, LV_SIZE_CONTENT);
    lv_obj_clear_flag(h.list, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(h.list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(h.list, 8, LV_STATE_DEFAULT);
    lv_obj_align(h.list, LV_ALIGN_TOP_MID, 0, 172);

    h.group = lv_group_create();

    for (size_t i = 0; i < MAX_DEVICE_ROWS; i++) {
        rd::ui::widgets::ListRowHandle row =
            rd::ui::widgets::createListRow(h.list, "", "", rd::ui::theme::hex(rd::ui::theme::color::TEXT_TERTIARY), 8);
        lv_obj_set_style_pad_top(row.row, 12, LV_STATE_DEFAULT);
        lv_obj_set_style_pad_bottom(row.row, 12, LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(row.nameLabel, &rd_font_archivo_600_14, LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(row.valueLabel, &rd_font_archivo_600_11, LV_STATE_DEFAULT);
        h.rows[i] = row.row;
        h.rowNames[i] = row.nameLabel;
        h.rowStates[i] = row.valueLabel;
        h.rowDots[i] = rd::ui::widgets::createDot(row.leadingSlot, 8, rd::ui::theme::hex(rd::ui::theme::color::IDLE_DOT));
        lv_obj_center(h.rowDots[i]);
        lv_obj_add_flag(row.row, LV_OBJ_FLAG_HIDDEN);
        lv_group_add_obj(h.group, row.row);
    }

    lv_obj_t* footer = lv_label_create(h.screen);
    lv_label_set_text(footer, "TAP TO PAIR · HOLD TO FORGET");
    lv_obj_set_style_text_font(footer, &rd_font_archivo_600_11, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(footer, rd::ui::theme::hex(rd::ui::theme::color::TEXT_TERTIARY), LV_STATE_DEFAULT);
    lv_obj_align(footer, LV_ALIGN_BOTTOM_MID, 0, -40);

    return h;
}

void update(Handles& h, const rd::ui::DeviceRow* rows, size_t count, bool scanning,
            const char* connectingName) {
    using rd::ui::DeviceConnState;

    if (scanning && !h.haloActive) {
        lv_obj_clear_flag(h.halo, LV_OBJ_FLAG_HIDDEN);
        rd::ui::widgets::startPulseHalo(h.halo, 1600);
        h.haloActive = true;
    } else if (!scanning && h.haloActive) {
        rd::ui::widgets::stopPulseHalo(h.halo);
        lv_obj_add_flag(h.halo, LV_OBJ_FLAG_HIDDEN);
        h.haloActive = false;
    }

    if (connectingName && connectingName[0] != '\0') {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "Connecting to %s…", connectingName);
        lv_label_set_text(h.statusLine, buf);
    } else {
        lv_label_set_text(h.statusLine, "Scanning for devices");
    }

    const size_t n = count < MAX_DEVICE_ROWS ? count : MAX_DEVICE_ROWS;
    for (size_t i = 0; i < n; i++) {
        lv_obj_clear_flag(h.rows[i], LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(h.rowNames[i], rows[i].name);

        lv_color_t dotColor, stateColor;
        const char* stateText;
        switch (rows[i].state) {
            case DeviceConnState::Connected:
                dotColor = rd::ui::theme::hex(rd::ui::theme::color::CONNECTED_GREEN);
                stateColor = rd::ui::theme::hex(rd::ui::theme::color::CONNECTED_GREEN);
                stateText = "CONNECTED";
                break;
            case DeviceConnState::Connecting:
                dotColor = rd::ui::theme::hex(rd::ui::theme::color::CONNECTING_YELLOW);
                stateColor = rd::ui::theme::hex(rd::ui::theme::color::CONNECTING_YELLOW);
                stateText = "CONNECTING…";
                break;
            case DeviceConnState::Idle:
            default:
                dotColor = rd::ui::theme::hex(rd::ui::theme::color::IDLE_DOT);
                stateColor = rd::ui::theme::hex(rd::ui::theme::color::TEXT_TERTIARY);
                stateText = "PAIR";
                break;
        }
        rd::ui::widgets::setDotColor(h.rowDots[i], dotColor);
        lv_label_set_text(h.rowStates[i], stateText);
        lv_obj_set_style_text_color(h.rowStates[i], stateColor, LV_STATE_DEFAULT);
    }
    for (size_t i = n; i < h.activeRowCount; i++) {
        lv_obj_add_flag(h.rows[i], LV_OBJ_FLAG_HIDDEN);
    }
    h.activeRowCount = n;
}

void setRowCallback(const Handles& h, void (*tapCb)(int rowIndex), void (*forgetCb)(int rowIndex)) {
    struct RowCtx {
        void (*tap)(int);
        void (*forget)(int);
        int index;
    };
    for (size_t i = 0; i < MAX_DEVICE_ROWS; i++) {
        auto* ctx = new RowCtx{tapCb, forgetCb, static_cast<int>(i)};
        lv_obj_add_event_cb(
            h.rows[i],
            [](lv_event_t* e) {
                auto* c = static_cast<RowCtx*>(lv_event_get_user_data(e));
                if (c && c->tap) c->tap(c->index);
            },
            LV_EVENT_CLICKED, ctx);
        lv_obj_add_event_cb(
            h.rows[i],
            [](lv_event_t* e) {
                auto* c = static_cast<RowCtx*>(lv_event_get_user_data(e));
                if (c && c->forget) c->forget(c->index);
            },
            LV_EVENT_LONG_PRESSED, ctx);
        lv_obj_add_event_cb(
            h.rows[i], [](lv_event_t* e) { delete static_cast<RowCtx*>(lv_event_get_user_data(e)); },
            LV_EVENT_DELETE, ctx);
    }
}

}  // namespace rd::ui::screens::bluetooth
