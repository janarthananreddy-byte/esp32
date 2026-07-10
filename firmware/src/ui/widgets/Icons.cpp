#include "Icons.h"

namespace rd::ui::widgets::icons {

namespace {

lv_obj_t* makeIconBase(lv_obj_t* parent, int32_t w, int32_t h) {
    lv_obj_t* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, w, h);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    return obj;
}

void drawFilledCircle(lv_layer_t* layer, lv_area_t area, lv_color_t color) {
    lv_draw_rect_dsc_t dsc;
    lv_draw_rect_dsc_init(&dsc);
    dsc.bg_color = color;
    dsc.bg_opa = LV_OPA_COVER;
    dsc.border_width = 0;
    dsc.radius = LV_RADIUS_CIRCLE;
    lv_draw_rect(layer, &dsc, &area);
}

void drawLine(lv_layer_t* layer, lv_point_t p1, lv_point_t p2, int32_t width, lv_color_t color,
              bool round = true) {
    lv_draw_line_dsc_t dsc;
    lv_draw_line_dsc_init(&dsc);
    dsc.color = color;
    dsc.width = width;
    dsc.p1 = p1;
    dsc.p2 = p2;
    dsc.round_start = round;
    dsc.round_end = round;
    lv_draw_line(layer, &dsc);
}

lv_area_t objCoords(lv_obj_t* obj) {
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    return a;
}

// -----------------------------------------------------------------------
// Bluetooth rune: 6-point polyline, viewBox 16x16, path
// "M4 4.5 L12 11.5 L8 15 L8 1 L12 4.5 L4 11.5"
// -----------------------------------------------------------------------
struct ColorParam {
    lv_color_t color;
};

void bluetoothDrawCb(lv_event_t* e) {
    auto* p = static_cast<ColorParam*>(lv_event_get_user_data(e));
    lv_obj_t* obj = lv_event_get_target_obj(e);
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t area = objCoords(obj);
    const int32_t w = lv_area_get_width(&area);
    const int32_t h = lv_area_get_height(&area);

    auto pt = [&](float vx, float vy) -> lv_point_t {
        return {static_cast<int32_t>(area.x1 + vx / 16.0f * w),
                static_cast<int32_t>(area.y1 + vy / 16.0f * h)};
    };

    const int32_t lineWidth = LV_MAX(1, w / 9);
    const lv_point_t p0 = pt(4, 4.5f), p1 = pt(12, 11.5f), p2 = pt(8, 15), p3 = pt(8, 1),
                      p4 = pt(12, 4.5f), p5 = pt(4, 11.5f);

    drawLine(layer, p0, p1, lineWidth, p->color);
    drawLine(layer, p1, p2, lineWidth, p->color);
    drawLine(layer, p2, p3, lineWidth, p->color);
    drawLine(layer, p3, p4, lineWidth, p->color);
    drawLine(layer, p4, p5, lineWidth, p->color);
}

void deleteParamCb(lv_event_t* e) {
    delete static_cast<ColorParam*>(lv_event_get_user_data(e));
}

// -----------------------------------------------------------------------
// Sun: filled center disc + 8 radial rays.
// -----------------------------------------------------------------------
void sunDrawCb(lv_event_t* e) {
    auto* p = static_cast<ColorParam*>(lv_event_get_user_data(e));
    lv_obj_t* obj = lv_event_get_target_obj(e);
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t area = objCoords(obj);
    const int32_t w = lv_area_get_width(&area);
    const int32_t h = lv_area_get_height(&area);
    const int32_t cx = area.x1 + w / 2;
    const int32_t cy = area.y1 + h / 2;
    const int32_t discR = w * 3 / 10;   // ~3.2/16 of viewBox
    const int32_t rayInner = w * 4 / 10;
    const int32_t rayOuter = w / 2 - 1;

    lv_area_t discArea = {cx - discR, cy - discR, cx + discR, cy + discR};
    drawFilledCircle(layer, discArea, p->color);

    const int32_t lineWidth = LV_MAX(1, w / 11);
    for (int i = 0; i < 8; i++) {
        const int16_t angleDeg = i * 45;
        const lv_point_t inner = {static_cast<int32_t>(cx + rayInner * lv_trigo_cos(angleDeg) / 32767.0f),
                                   static_cast<int32_t>(cy + rayInner * lv_trigo_sin(angleDeg) / 32767.0f)};
        const lv_point_t outer = {static_cast<int32_t>(cx + rayOuter * lv_trigo_cos(angleDeg) / 32767.0f),
                                   static_cast<int32_t>(cy + rayOuter * lv_trigo_sin(angleDeg) / 32767.0f)};
        drawLine(layer, inner, outer, lineWidth, p->color);
    }
}

// -----------------------------------------------------------------------
// Cloud: 3 overlapping filled circles (classic "cloud from circles" build).
// -----------------------------------------------------------------------
void cloudDrawCb(lv_event_t* e) {
    auto* p = static_cast<ColorParam*>(lv_event_get_user_data(e));
    lv_obj_t* obj = lv_event_get_target_obj(e);
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t area = objCoords(obj);
    const int32_t w = lv_area_get_width(&area);
    const int32_t h = lv_area_get_height(&area);
    const int32_t baseY = area.y1 + h * 2 / 3;

    const int32_t rSmall = w * 3 / 10;
    const int32_t rMed = w * 11 / 30;
    const int32_t rBig = w * 2 / 5;

    lv_area_t left = {area.x1 + w / 5 - rSmall, baseY - rSmall, area.x1 + w / 5 + rSmall, baseY + rSmall};
    lv_area_t mid = {area.x1 + w / 2 - rBig, baseY - rBig - h / 8, area.x1 + w / 2 + rBig,
                      baseY + rBig - h / 8};
    lv_area_t right = {area.x1 + w * 4 / 5 - rMed, baseY - rMed, area.x1 + w * 4 / 5 + rMed,
                        baseY + rMed};

    drawFilledCircle(layer, left, p->color);
    drawFilledCircle(layer, mid, p->color);
    drawFilledCircle(layer, right, p->color);

    // Fill the gap under the circles so the blob reads as one solid shape.
    lv_draw_rect_dsc_t rectDsc;
    lv_draw_rect_dsc_init(&rectDsc);
    rectDsc.bg_color = p->color;
    rectDsc.bg_opa = LV_OPA_COVER;
    rectDsc.border_width = 0;
    lv_area_t base = {area.x1 + w / 10, baseY - rSmall / 2, area.x1 + w * 9 / 10, baseY + rSmall};
    lv_draw_rect(layer, &rectDsc, &base);
}

// -----------------------------------------------------------------------
// Rain: cloud (gray) + 3 short diagonal droplet lines (blue).
// -----------------------------------------------------------------------
struct TwoColorParam {
    lv_color_t cloudColor;
    lv_color_t dropColor;
};

void rainDrawCb(lv_event_t* e) {
    auto* p = static_cast<TwoColorParam*>(lv_event_get_user_data(e));
    lv_obj_t* obj = lv_event_get_target_obj(e);
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t area = objCoords(obj);
    const int32_t w = lv_area_get_width(&area);
    const int32_t h = lv_area_get_height(&area);

    // Cloud silhouette compressed into the upper portion of the box, drawn
    // inline (same 3-circles-plus-base construction as cloudDrawCb) so the
    // droplets below have room.
    const int32_t baseY = area.y1 + h * 2 / 5;
    const int32_t rSmall = w * 3 / 10;
    const int32_t rBig = w * 2 / 5;
    lv_area_t left = {area.x1 + w / 5 - rSmall, baseY - rSmall, area.x1 + w / 5 + rSmall, baseY + rSmall};
    lv_area_t mid = {area.x1 + w / 2 - rBig, baseY - rBig - h / 10, area.x1 + w / 2 + rBig,
                      baseY + rBig - h / 10};
    lv_area_t right = {area.x1 + w * 4 / 5 - rSmall, baseY - rSmall, area.x1 + w * 4 / 5 + rSmall,
                        baseY + rSmall};
    drawFilledCircle(layer, left, p->cloudColor);
    drawFilledCircle(layer, mid, p->cloudColor);
    drawFilledCircle(layer, right, p->cloudColor);

    lv_draw_rect_dsc_t rectDsc;
    lv_draw_rect_dsc_init(&rectDsc);
    rectDsc.bg_color = p->cloudColor;
    rectDsc.bg_opa = LV_OPA_COVER;
    rectDsc.border_width = 0;
    lv_area_t base = {area.x1 + w / 10, baseY - rSmall / 2, area.x1 + w * 9 / 10, baseY + rSmall};
    lv_draw_rect(layer, &rectDsc, &base);

    // 3 droplets below the cloud.
    const int32_t dropY0 = area.y1 + h * 3 / 4;
    const int32_t dropY1 = area.y2;
    const int32_t lineWidth = LV_MAX(1, w / 11);
    for (int i = 0; i < 3; i++) {
        const int32_t x = area.x1 + w * (2 + 3 * i) / 10;
        drawLine(layer, {x, dropY0}, {x - w / 20, dropY1}, lineWidth, p->dropColor);
    }
}

// -----------------------------------------------------------------------
// Moon: big filled disc, smaller bg-colored disc offset up-right to carve
// a crescent -- geometric equivalent of the SVG's two-arc path.
// -----------------------------------------------------------------------
void moonDrawCb(lv_event_t* e) {
    auto* p = static_cast<TwoColorParam*>(lv_event_get_user_data(e));
    lv_obj_t* obj = lv_event_get_target_obj(e);
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t area = objCoords(obj);
    const int32_t w = lv_area_get_width(&area);
    const int32_t h = lv_area_get_height(&area);
    const int32_t cx = area.x1 + w / 2;
    const int32_t cy = area.y1 + h / 2;
    const int32_t rBig = w * 7 / 16;

    lv_area_t big = {cx - rBig, cy - rBig, cx + rBig, cy + rBig};
    drawFilledCircle(layer, big, p->cloudColor /* used as the moon color here */);

    const int32_t rCut = w * 11 / 32;
    const int32_t cutCx = cx + w / 4;
    const int32_t cutCy = cy - h / 4;
    lv_area_t cut = {cutCx - rCut, cutCy - rCut, cutCx + rCut, cutCy + rCut};
    drawFilledCircle(layer, cut, p->dropColor /* used as the background color here */);
}

// -----------------------------------------------------------------------
// Brightness dial: stroked ring + 4 cardinal ticks.
// -----------------------------------------------------------------------
void brightnessDrawCb(lv_event_t* e) {
    auto* p = static_cast<ColorParam*>(lv_event_get_user_data(e));
    lv_obj_t* obj = lv_event_get_target_obj(e);
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t area = objCoords(obj);
    const int32_t w = lv_area_get_width(&area);
    const int32_t h = lv_area_get_height(&area);
    const int32_t cx = area.x1 + w / 2;
    const int32_t cy = area.y1 + h / 2;
    const int32_t r = w * 3 / 10;

    lv_draw_arc_dsc_t arcDsc;
    lv_draw_arc_dsc_init(&arcDsc);
    arcDsc.color = p->color;
    arcDsc.width = LV_MAX(1, w / 10);
    arcDsc.radius = r;
    arcDsc.center = {cx, cy};
    arcDsc.start_angle = 0;
    arcDsc.end_angle = 360;
    lv_draw_arc(layer, &arcDsc);

    const int32_t tickInner = r + w / 12;
    const int32_t tickOuter = w / 2 - 1;
    const int32_t lineWidth = LV_MAX(1, w / 10);
    // N, S, E, W ticks.
    drawLine(layer, {cx, cy - tickOuter}, {cx, cy - tickInner}, lineWidth, p->color, false);
    drawLine(layer, {cx, cy + tickInner}, {cx, cy + tickOuter}, lineWidth, p->color, false);
    drawLine(layer, {cx - tickOuter, cy}, {cx - tickInner, cy}, lineWidth, p->color, false);
    drawLine(layer, {cx + tickInner, cy}, {cx + tickOuter, cy}, lineWidth, p->color, false);
}

// -----------------------------------------------------------------------
// Play triangle: scanline-filled right-pointing triangle.
// -----------------------------------------------------------------------
void playTriangleDrawCb(lv_event_t* e) {
    auto* p = static_cast<ColorParam*>(lv_event_get_user_data(e));
    lv_obj_t* obj = lv_event_get_target_obj(e);
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t area = objCoords(obj);
    const int32_t w = lv_area_get_width(&area);
    const int32_t h = lv_area_get_height(&area);
    const int32_t apexX = area.x1 + w;
    const int32_t apexY = area.y1 + h / 2;

    for (int32_t row = 0; row < h; row++) {
        const int32_t y = area.y1 + row;
        // Top edge: (0,0)->(w,h/2); bottom edge: (0,h)->(w,h/2).
        float xRight;
        if (row <= h / 2) {
            const float t = (h > 0) ? static_cast<float>(row) / (h / 2.0f) : 0.0f;
            xRight = area.x1 + t * (apexX - area.x1);
        } else {
            const float t = (h > 0) ? static_cast<float>(h - row) / (h / 2.0f) : 0.0f;
            xRight = area.x1 + t * (apexX - area.x1);
        }
        drawLine(layer, {area.x1, y}, {static_cast<int32_t>(xRight), y}, 1, p->color, false);
    }
    (void)apexY;
}

}  // namespace

lv_obj_t* bluetooth(lv_obj_t* parent, int32_t size, lv_color_t color) {
    lv_obj_t* obj = makeIconBase(parent, size, size);
    auto* param = new ColorParam{color};
    lv_obj_add_event_cb(obj, bluetoothDrawCb, LV_EVENT_DRAW_MAIN, param);
    lv_obj_add_event_cb(obj, deleteParamCb, LV_EVENT_DELETE, param);
    return obj;
}

lv_obj_t* sun(lv_obj_t* parent, int32_t size, lv_color_t color) {
    lv_obj_t* obj = makeIconBase(parent, size, size);
    auto* param = new ColorParam{color};
    lv_obj_add_event_cb(obj, sunDrawCb, LV_EVENT_DRAW_MAIN, param);
    lv_obj_add_event_cb(obj, deleteParamCb, LV_EVENT_DELETE, param);
    return obj;
}

lv_obj_t* cloud(lv_obj_t* parent, int32_t size, lv_color_t color) {
    lv_obj_t* obj = makeIconBase(parent, size, size * 4 / 5);
    auto* param = new ColorParam{color};
    lv_obj_add_event_cb(obj, cloudDrawCb, LV_EVENT_DRAW_MAIN, param);
    lv_obj_add_event_cb(obj, deleteParamCb, LV_EVENT_DELETE, param);
    return obj;
}

lv_obj_t* rain(lv_obj_t* parent, int32_t size, lv_color_t cloudColor, lv_color_t dropColor) {
    lv_obj_t* obj = makeIconBase(parent, size, size);
    auto* param = new TwoColorParam{cloudColor, dropColor};
    lv_obj_add_event_cb(obj, rainDrawCb, LV_EVENT_DRAW_MAIN, param);
    lv_obj_add_event_cb(
        obj, [](lv_event_t* e) { delete static_cast<TwoColorParam*>(lv_event_get_user_data(e)); },
        LV_EVENT_DELETE, param);
    return obj;
}

lv_obj_t* moon(lv_obj_t* parent, int32_t size, lv_color_t color, lv_color_t bgColor) {
    lv_obj_t* obj = makeIconBase(parent, size, size);
    auto* param = new TwoColorParam{color, bgColor};
    lv_obj_add_event_cb(obj, moonDrawCb, LV_EVENT_DRAW_MAIN, param);
    lv_obj_add_event_cb(
        obj, [](lv_event_t* e) { delete static_cast<TwoColorParam*>(lv_event_get_user_data(e)); },
        LV_EVENT_DELETE, param);
    return obj;
}

lv_obj_t* brightnessDial(lv_obj_t* parent, int32_t size, lv_color_t color) {
    lv_obj_t* obj = makeIconBase(parent, size, size);
    auto* param = new ColorParam{color};
    lv_obj_add_event_cb(obj, brightnessDrawCb, LV_EVENT_DRAW_MAIN, param);
    lv_obj_add_event_cb(obj, deleteParamCb, LV_EVENT_DELETE, param);
    return obj;
}

lv_obj_t* playTriangle(lv_obj_t* parent, int32_t width, int32_t height, lv_color_t color) {
    lv_obj_t* obj = makeIconBase(parent, width, height);
    auto* param = new ColorParam{color};
    lv_obj_add_event_cb(obj, playTriangleDrawCb, LV_EVENT_DRAW_MAIN, param);
    lv_obj_add_event_cb(obj, deleteParamCb, LV_EVENT_DELETE, param);
    return obj;
}

}  // namespace rd::ui::widgets::icons
