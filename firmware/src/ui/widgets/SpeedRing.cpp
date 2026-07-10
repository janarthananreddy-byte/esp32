#include "SpeedRing.h"

#include "../theme/Theme.h"

namespace rd::ui::widgets {

namespace {
constexpr int32_t TICK_COUNT = 100;
constexpr float TICK_ANGLE_DEG = 360.0f / TICK_COUNT;  // 3.6
constexpr float ARC_START_DEG = 170.0f;
constexpr float ARC_SPAN_DEG = 200.0f;
constexpr float TICK_FILL_RATIO = 0.42f;  // SVG dasharray ".42 .58"
constexpr int32_t RING_RADIUS = 192;
constexpr int32_t RING_STROKE_WIDTH = 16;
}  // namespace

void SpeedRing::create(lv_obj_t* parent) {
    obj_ = lv_obj_create(parent);
    lv_obj_remove_style_all(obj_);  // fully custom-drawn, no default panel chrome
    lv_obj_set_size(obj_, 412, 412);
    lv_obj_set_pos(obj_, 0, 0);
    lv_obj_clear_flag(obj_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(obj_, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_add_event_cb(obj_, drawEventCb, LV_EVENT_DRAW_MAIN, this);
}

lv_color_t SpeedRing::currentZoneColor() const {
    return lv_color_mix(colorTo_, colorFrom_, colorBlend_);
}

void SpeedRing::colorAnimExecCb(void* var, int32_t value) {
    auto* self = static_cast<SpeedRing*>(var);
    self->colorBlend_ = static_cast<uint8_t>(value);
    if (self->obj_) lv_obj_invalidate(self->obj_);
}

void SpeedRing::setSpeed(float speedKmh, float maxSpeedKmh, lv_color_t zoneColor) {
    const float pct = (maxSpeedKmh > 0.0f) ? (speedKmh / maxSpeedKmh) : 0.0f;
    fillDeg_ = LV_MIN(ARC_SPAN_DEG, pct * ARC_SPAN_DEG);

    if (!lv_color_eq(zoneColor, colorTo_)) {
        // Snapshot whatever color is currently on-screen as the new
        // blend's starting point, so a zone change mid-animation doesn't
        // jump.
        colorFrom_ = currentZoneColor();
        colorTo_ = zoneColor;

        lv_anim_init(&colorAnim_);
        lv_anim_set_var(&colorAnim_, this);
        lv_anim_set_exec_cb(&colorAnim_, colorAnimExecCb);
        lv_anim_set_values(&colorAnim_, 0, 255);
        lv_anim_set_time(&colorAnim_, 800);  // docs/DESIGN_SPEC.md: "transitions ... over 0.8s"
        lv_anim_set_path_cb(&colorAnim_, lv_anim_path_ease_out);
        lv_anim_start(&colorAnim_);
    } else if (obj_) {
        lv_obj_invalidate(obj_);
    }
}

void SpeedRing::drawEventCb(lv_event_t* e) {
    auto* self = static_cast<SpeedRing*>(lv_event_get_user_data(e));
    lv_obj_t* obj = lv_event_get_target_obj(e);
    lv_layer_t* layer = lv_event_get_layer(e);

    lv_area_t coords;
    lv_obj_get_coords(obj, &coords);
    const lv_point_t center = {static_cast<int32_t>(coords.x1 + 206), static_cast<int32_t>(coords.y1 + 206)};

    const lv_color_t trackColor = rd::ui::theme::hex(rd::ui::theme::color::RING_TICK_TRACK);
    const lv_color_t fillColor = self->currentZoneColor();

    lv_draw_arc_dsc_t dsc;
    lv_draw_arc_dsc_init(&dsc);
    dsc.width = RING_STROKE_WIDTH;
    dsc.radius = RING_RADIUS;
    dsc.center = center;
    dsc.rounded = false;  // ring ticks use butt caps; only the boot spinner uses round caps

    for (int32_t i = 0; i < TICK_COUNT; i++) {
        const float offset = i * TICK_ANGLE_DEG;
        if (offset >= ARC_SPAN_DEG) continue;  // outside the 200-degree visible span

        const float tickStart = ARC_START_DEG + offset;
        const float tickEnd = tickStart + (TICK_ANGLE_DEG * TICK_FILL_RATIO);

        dsc.color = (offset < self->fillDeg_) ? fillColor : trackColor;
        dsc.start_angle = static_cast<int32_t>(tickStart) % 360;
        dsc.end_angle = static_cast<int32_t>(tickEnd) % 360;

        lv_draw_arc(layer, &dsc);
    }
}

}  // namespace rd::ui::widgets
