#include "ListRow.h"

#include "../theme/Theme.h"

namespace rd::ui::widgets {

ListRowHandle createListRow(lv_obj_t* parent, const char* name, const char* value,
                             lv_color_t valueColor, int32_t leadingSizePx) {
    ListRowHandle h;

    h.row = lv_obj_create(parent);
    lv_obj_remove_style_all(h.row);
    lv_obj_add_style(h.row, &rd::ui::theme::styles().card, LV_STATE_DEFAULT);
    lv_obj_add_style(h.row, &rd::ui::theme::styles().cardPressed, LV_STATE_PRESSED);
    lv_obj_set_width(h.row, LV_PCT(100));
    lv_obj_set_height(h.row, LV_SIZE_CONTENT);
    lv_obj_add_flag(h.row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(h.row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(h.row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(h.row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(h.row, 12, LV_STATE_DEFAULT);

    h.leadingSlot = lv_obj_create(h.row);
    lv_obj_remove_style_all(h.leadingSlot);
    lv_obj_set_size(h.leadingSlot, leadingSizePx, leadingSizePx);
    lv_obj_clear_flag(h.leadingSlot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(h.leadingSlot, LV_OBJ_FLAG_CLICKABLE);

    h.nameLabel = lv_label_create(h.row);
    lv_label_set_text(h.nameLabel, name);
    lv_obj_set_style_text_color(h.nameLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY),
                                 LV_STATE_DEFAULT);
    lv_obj_set_flex_grow(h.nameLabel, 1);

    h.valueLabel = lv_label_create(h.row);
    lv_label_set_text(h.valueLabel, value);
    lv_obj_set_style_text_color(h.valueLabel, valueColor, LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(h.valueLabel, LV_TEXT_ALIGN_RIGHT, LV_STATE_DEFAULT);

    return h;
}

void setRowValue(const ListRowHandle& row, const char* value, lv_color_t color) {
    lv_label_set_text(row.valueLabel, value);
    lv_obj_set_style_text_color(row.valueLabel, color, LV_STATE_DEFAULT);
}

void setRowName(const ListRowHandle& row, const char* name) { lv_label_set_text(row.nameLabel, name); }

}  // namespace rd::ui::widgets
