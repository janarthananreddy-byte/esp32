#include "StatusChip.h"

namespace rd::ui::widgets {

lv_obj_t* createDot(lv_obj_t* parent, int32_t sizePx, lv_color_t color) {
    lv_obj_t* dot = lv_obj_create(parent);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, sizePx, sizePx);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(dot, color, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(dot, 0, LV_STATE_DEFAULT);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE);
    return dot;
}

void setDotColor(lv_obj_t* dot, lv_color_t color) {
    lv_obj_set_style_bg_color(dot, color, LV_STATE_DEFAULT);
}

namespace {
void scaleAnimExecCb(void* var, int32_t value) {
    lv_obj_set_style_transform_scale(static_cast<lv_obj_t*>(var), value, LV_STATE_DEFAULT);
}
void opaAnimExecCb(void* var, int32_t value) {
    lv_obj_set_style_opa(static_cast<lv_obj_t*>(var), static_cast<lv_opa_t>(value), LV_STATE_DEFAULT);
}
}  // namespace

void startPulseHalo(lv_obj_t* obj, uint32_t periodMs) {
    const int32_t w = lv_obj_get_width(obj);
    const int32_t h = lv_obj_get_height(obj);
    lv_obj_set_style_transform_pivot_x(obj, w / 2, LV_STATE_DEFAULT);
    lv_obj_set_style_transform_pivot_y(obj, h / 2, LV_STATE_DEFAULT);

    // Scale: 1.0 -> 1.9 (LVGL transform_scale unit: 256 == 100%).
    lv_anim_t scaleAnim;
    lv_anim_init(&scaleAnim);
    lv_anim_set_var(&scaleAnim, obj);
    lv_anim_set_exec_cb(&scaleAnim, scaleAnimExecCb);
    lv_anim_set_values(&scaleAnim, 256, static_cast<int32_t>(256 * 1.9f));
    lv_anim_set_time(&scaleAnim, periodMs);
    lv_anim_set_path_cb(&scaleAnim, lv_anim_path_ease_out);
    lv_anim_set_repeat_count(&scaleAnim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&scaleAnim);

    // Opacity: 0.5 -> 0 (LV_OPA range 0-255; 0.5*255 ~= 128).
    lv_anim_t opaAnim;
    lv_anim_init(&opaAnim);
    lv_anim_set_var(&opaAnim, obj);
    lv_anim_set_exec_cb(&opaAnim, opaAnimExecCb);
    lv_anim_set_values(&opaAnim, 128, 0);
    lv_anim_set_time(&opaAnim, periodMs);
    lv_anim_set_path_cb(&opaAnim, lv_anim_path_ease_out);
    lv_anim_set_repeat_count(&opaAnim, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&opaAnim);
}

void stopPulseHalo(lv_obj_t* obj) {
    lv_anim_delete(obj, scaleAnimExecCb);
    lv_anim_delete(obj, opaAnimExecCb);
}

void startDotPulse(lv_obj_t* obj, uint32_t periodMs, uint32_t delayMs) {
    // Triangle-wave opacity between ~0.2 and 1.0, approximating the
    // 0%/20%->1->100% "rd-dots" CSS keyframe closely enough for a 6px dot.
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, obj);
    lv_anim_set_exec_cb(&a, opaAnimExecCb);
    lv_anim_set_values(&a, 51, 255);
    lv_anim_set_time(&a, periodMs / 2);
    lv_anim_set_playback_time(&a, periodMs / 2);
    lv_anim_set_delay(&a, delayMs);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_start(&a);
}

}  // namespace rd::ui::widgets
