#include "NavOverlay.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "../theme/Theme.h"
#include "../theme/fonts/ridedial_fonts.h"

namespace rd::ui::screens::navoverlay {

namespace {
// Our generated fonts are subset to digits/uppercase/punctuation (see
// ui/theme/fonts/README.md) so turn direction is rendered as short
// uppercase text rather than an arrow glyph.
const char* turnLabelText(rd::ble::codec::NavTurn t) {
    using rd::ble::codec::NavTurn;
    switch (t) {
        case NavTurn::Left: return "LEFT";
        case NavTurn::Right: return "RIGHT";
        case NavTurn::SlightLeft: return "SLIGHT LEFT";
        case NavTurn::SlightRight: return "SLIGHT RIGHT";
        case NavTurn::UTurn: return "U-TURN";
        case NavTurn::Straight: return "STRAIGHT";
        case NavTurn::Arrive: return "ARRIVE";
    }
    return "STRAIGHT";
}
}  // namespace

Handles create() {
    Handles h;
    h.banner = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(h.banner);
    lv_obj_add_style(h.banner, &rd::ui::theme::styles().card, LV_STATE_DEFAULT);
    lv_obj_set_size(h.banner, 300, 64);
    lv_obj_align(h.banner, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_clear_flag(h.banner, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(h.banner, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(h.banner, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(h.banner, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(h.banner, LV_OBJ_FLAG_HIDDEN);

    h.turnLabel = lv_label_create(h.banner);
    lv_obj_set_style_text_font(h.turnLabel, &rd_font_archivo_600_15, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.turnLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY), LV_STATE_DEFAULT);

    h.streetLabel = lv_label_create(h.banner);
    lv_obj_set_style_text_font(h.streetLabel, &rd_font_archivo_600_12, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.streetLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY), LV_STATE_DEFAULT);

    h.etaLabel = lv_label_create(h.banner);
    lv_obj_set_style_text_font(h.etaLabel, &rd_font_archivo_600_11, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.etaLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_TERTIARY), LV_STATE_DEFAULT);

    return h;
}

void update(const Handles& h, const rd::ble::codec::NavState& nav) {
    if (!nav.active) {
        lv_obj_add_flag(h.banner, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_clear_flag(h.banner, LV_OBJ_FLAG_HIDDEN);

    char turnBuf[48];
    std::snprintf(turnBuf, sizeof(turnBuf), "%s · %um", turnLabelText(nav.nextTurn), nav.distanceM);
    lv_label_set_text(h.turnLabel, turnBuf);

    lv_label_set_text(h.streetLabel, nav.street.c_str());

    char etaBuf[48];
    std::snprintf(etaBuf, sizeof(etaBuf), "ETA %s · %u MIN", nav.eta.c_str(), nav.etaMinutes);
    lv_label_set_text(h.etaLabel, etaBuf);
}

}  // namespace rd::ui::screens::navoverlay
