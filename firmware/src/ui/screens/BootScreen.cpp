#include "BootScreen.h"

#include <cstdio>

#include "../theme/Theme.h"
#include "../theme/fonts/ridedial_fonts.h"
#include "../widgets/StatusChip.h"

namespace rd::ui::screens::boot {

namespace {
void spinnerAnimExecCb(void* var, int32_t value) {
    lv_arc_set_bg_angles(static_cast<lv_obj_t*>(var), 0, 360);  // keep track full circle
    lv_arc_set_angles(static_cast<lv_obj_t*>(var), value, value + 79);  // 22% of 360 = ~79 deg
}
}  // namespace

lv_obj_t* create() {
    lv_obj_t* scr = lv_obj_create(nullptr);
    lv_obj_remove_style_all(scr);
    lv_obj_add_style(scr, &rd::ui::theme::styles().screenBg, LV_STATE_DEFAULT);
    lv_obj_set_size(scr, 412, 412);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // Spinning ring: track #1d1e22 width 10, green 22%-of-circumference arc,
    // rounded caps, rotating 360deg/1.6s linear infinite.
    lv_obj_t* arc = lv_arc_create(scr);
    lv_obj_remove_style(arc, nullptr, LV_PART_KNOB);
    lv_obj_set_size(arc, 384, 384);
    lv_obj_center(arc);
    lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_arc_set_angles(arc, 0, 79);
    lv_obj_set_style_arc_width(arc, 10, LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, rd::ui::theme::hex(rd::ui::theme::color::TRACK_SURFACE), LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 10, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc, rd::ui::theme::hex(rd::ui::theme::color::ACCENT_DEFAULT),
                                LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);

    lv_anim_t spinAnim;
    lv_anim_init(&spinAnim);
    lv_anim_set_var(&spinAnim, arc);
    lv_anim_set_exec_cb(&spinAnim, spinnerAnimExecCb);
    lv_anim_set_values(&spinAnim, 0, 360);
    lv_anim_set_time(&spinAnim, 1600);
    lv_anim_set_path_cb(&spinAnim, lv_anim_path_linear);
    lv_anim_set_repeat_count(&spinAnim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&spinAnim);

    // Center content: wordmark, "STARTING UP", 3 dots.
    lv_obj_t* content = lv_obj_create(scr);
    lv_obj_remove_style_all(content);
    lv_obj_set_size(content, 300, 140);
    lv_obj_center(content);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(content, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(content, 14, LV_STATE_DEFAULT);

    lv_obj_t* wordmark = lv_label_create(content);
    lv_label_set_recolor(wordmark, true);
    char buf[48];
    std::snprintf(buf, sizeof(buf), "RIDE#%06lX DIAL#",
                  static_cast<unsigned long>(rd::ui::theme::color::ACCENT_DEFAULT));
    lv_label_set_text(wordmark, buf);
    lv_obj_set_style_text_font(wordmark, &rd_font_barlow_700_64, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(wordmark, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY),
                                 LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(wordmark, 3, LV_STATE_DEFAULT);  // ~.04em at 64px

    lv_obj_t* starting = lv_label_create(content);
    lv_label_set_text(starting, "STARTING UP");
    lv_obj_set_style_text_font(starting, &rd_font_archivo_600_12, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(starting, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY),
                                 LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(starting, 4, LV_STATE_DEFAULT);  // ~.3em at 12px

    lv_obj_t* dotsRow = lv_obj_create(content);
    lv_obj_remove_style_all(dotsRow);
    lv_obj_set_size(dotsRow, LV_SIZE_CONTENT, 6);
    lv_obj_clear_flag(dotsRow, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(dotsRow, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(dotsRow, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(dotsRow, 6, LV_STATE_DEFAULT);

    const lv_color_t accent = rd::ui::theme::hex(rd::ui::theme::color::ACCENT_DEFAULT);
    for (int i = 0; i < 3; i++) {
        lv_obj_t* dot = rd::ui::widgets::createDot(dotsRow, 6, accent);
        rd::ui::widgets::startDotPulse(dot, 1200, i * 200);
    }

    return scr;
}

}  // namespace rd::ui::screens::boot
