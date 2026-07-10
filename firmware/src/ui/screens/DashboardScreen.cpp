#include "DashboardScreen.h"

#include <cstdio>

#include "../../bluetooth/codecs/WeatherCodec.h"
#include "../theme/Theme.h"
#include "../theme/fonts/ridedial_fonts.h"
#include "../widgets/Icons.h"

namespace rd::ui::screens::dashboard {

namespace {
void rebuildWeatherIcon(Handles& h, int condition) {
    if (h.weatherIconSlot) {
        lv_obj_clean(h.weatherIconSlot);
    }
    using rd::ble::codec::WeatherCondition;
    switch (static_cast<WeatherCondition>(condition)) {
        case WeatherCondition::Sunny:
            rd::ui::widgets::icons::sun(h.weatherIconSlot, 15, rd::ui::theme::hex(rd::ui::theme::color::ZONE_EASY));
            break;
        case WeatherCondition::Cloudy:
            rd::ui::widgets::icons::cloud(h.weatherIconSlot, 17, rd::ui::theme::hex(rd::ui::theme::color::CLOUD_GRAY));
            break;
        case WeatherCondition::Rainy:
            rd::ui::widgets::icons::rain(h.weatherIconSlot, 17, rd::ui::theme::hex(rd::ui::theme::color::CLOUD_GRAY),
                                          rd::ui::theme::hex(rd::ui::theme::color::BLUETOOTH_BLUE));
            break;
    }
}
}  // namespace

Handles create() {
    Handles h;
    h.screen = lv_obj_create(nullptr);
    lv_obj_remove_style_all(h.screen);
    lv_obj_add_style(h.screen, &rd::ui::theme::styles().screenBg, LV_STATE_DEFAULT);
    lv_obj_set_size(h.screen, 412, 412);
    lv_obj_clear_flag(h.screen, LV_OBJ_FLAG_SCROLLABLE);

    h.ring.create(h.screen);

    // Status row, top 38px.
    lv_obj_t* statusRow = lv_obj_create(h.screen);
    lv_obj_remove_style_all(statusRow);
    lv_obj_set_size(statusRow, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_clear_flag(statusRow, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(statusRow, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(statusRow, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(statusRow, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(statusRow, 11, LV_STATE_DEFAULT);
    lv_obj_align(statusRow, LV_ALIGN_TOP_MID, 0, 38);

    rd::ui::widgets::icons::bluetooth(statusRow, 13, rd::ui::theme::hex(rd::ui::theme::color::BLUETOOTH_BLUE));

    h.weatherIconSlot = lv_obj_create(statusRow);
    lv_obj_remove_style_all(h.weatherIconSlot);
    lv_obj_set_size(h.weatherIconSlot, 17, 17);
    lv_obj_clear_flag(h.weatherIconSlot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(h.weatherIconSlot, LV_OBJ_FLAG_CLICKABLE);

    h.tempLabel = lv_label_create(statusRow);
    lv_label_set_text(h.tempLabel, "--°");
    lv_obj_set_style_text_font(h.tempLabel, &rd_font_archivo_600_15, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.tempLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY),
                                 LV_STATE_DEFAULT);

    // Clock, top 60px.
    h.clockLabel = lv_label_create(h.screen);
    lv_label_set_text(h.clockLabel, "--:--");
    lv_obj_set_style_text_font(h.clockLabel, &rd_font_barlow_700_40, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.clockLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY),
                                 LV_STATE_DEFAULT);
    lv_obj_align(h.clockLabel, LV_ALIGN_TOP_MID, 0, 60);

    // Speed block, top 106px.
    lv_obj_t* speedBlock = lv_obj_create(h.screen);
    lv_obj_remove_style_all(speedBlock);
    lv_obj_set_size(speedBlock, 300, LV_SIZE_CONTENT);
    lv_obj_clear_flag(speedBlock, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(speedBlock, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(speedBlock, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(speedBlock, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_align(speedBlock, LV_ALIGN_TOP_MID, 0, 106);

    h.speedLabel = lv_label_create(speedBlock);
    lv_label_set_text(h.speedLabel, "0.0");
    lv_obj_set_style_text_font(h.speedLabel, &rd_font_barlow_700_118, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.speedLabel, rd::ui::theme::zoneColor(0), LV_STATE_DEFAULT);

    h.speedSubLabel = lv_label_create(speedBlock);
    lv_label_set_recolor(h.speedSubLabel, true);
    lv_label_set_text(h.speedSubLabel, "SPEED KM/H · EASY");
    lv_obj_set_style_text_font(h.speedSubLabel, &rd_font_archivo_600_12, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.speedSubLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY),
                                 LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(h.speedSubLabel, 3, LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(h.speedSubLabel, 3, LV_STATE_DEFAULT);

    // Music row, margin-top 12px from the sub-label.
    h.musicRow = lv_obj_create(speedBlock);
    lv_obj_remove_style_all(h.musicRow);
    lv_obj_set_size(h.musicRow, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_clear_flag(h.musicRow, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(h.musicRow, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(h.musicRow, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(h.musicRow, 8, LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(h.musicRow, 12, LV_STATE_DEFAULT);
    lv_obj_add_flag(h.musicRow, LV_OBJ_FLAG_CLICKABLE);

    h.musicPlayButton = lv_obj_create(h.musicRow);
    lv_obj_remove_style_all(h.musicPlayButton);
    lv_obj_set_size(h.musicPlayButton, 24, 24);
    lv_obj_set_style_radius(h.musicPlayButton, LV_RADIUS_CIRCLE, LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(h.musicPlayButton, rd::ui::theme::hex(rd::ui::theme::color::TRACK_SURFACE),
                               LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(h.musicPlayButton, LV_OPA_COVER, LV_STATE_DEFAULT);
    lv_obj_clear_flag(h.musicPlayButton, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t* playTri =
        rd::ui::widgets::icons::playTriangle(h.musicPlayButton, 9, 10, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY));
    lv_obj_align(playTri, LV_ALIGN_CENTER, 1, 0);

    h.musicTitleLabel = lv_label_create(h.musicRow);
    lv_label_set_long_mode(h.musicTitleLabel, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_width(h.musicTitleLabel, 180);
    lv_label_set_text(h.musicTitleLabel, "");
    lv_obj_set_style_text_font(h.musicTitleLabel, &rd_font_archivo_600_13, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.musicTitleLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY),
                                 LV_STATE_DEFAULT);

    // Bottom stat row, bottom 52px: DIST | divider | SEGMENT.
    lv_obj_t* statRow = lv_obj_create(h.screen);
    lv_obj_remove_style_all(statRow);
    lv_obj_set_size(statRow, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_clear_flag(statRow, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(statRow, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(statRow, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(statRow, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(statRow, 36, LV_STATE_DEFAULT);
    lv_obj_align(statRow, LV_ALIGN_BOTTOM_MID, 0, -52);

    lv_obj_t* distCol = lv_obj_create(statRow);
    lv_obj_remove_style_all(distCol);
    lv_obj_set_size(distCol, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_clear_flag(distCol, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(distCol, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(distCol, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    h.distValueLabel = lv_label_create(distCol);
    lv_label_set_text(h.distValueLabel, "0.00");
    lv_obj_set_style_text_font(h.distValueLabel, &rd_font_barlow_700_38, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.distValueLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_PRIMARY),
                                 LV_STATE_DEFAULT);

    h.distUnitLabel = lv_label_create(distCol);
    lv_label_set_text(h.distUnitLabel, "DIST KM");
    lv_obj_set_style_text_font(h.distUnitLabel, &rd_font_archivo_600_10, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.distUnitLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY),
                                 LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(h.distUnitLabel, 2, LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(h.distUnitLabel, 4, LV_STATE_DEFAULT);

    lv_obj_t* divider = lv_obj_create(statRow);
    lv_obj_remove_style_all(divider);
    lv_obj_add_style(divider, &rd::ui::theme::styles().divider, LV_STATE_DEFAULT);
    lv_obj_set_size(divider, 1, 40);

    lv_obj_t* segCol = lv_obj_create(statRow);
    lv_obj_remove_style_all(segCol);
    lv_obj_set_size(segCol, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_clear_flag(segCol, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(segCol, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(segCol, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    h.segmentValueLabel = lv_label_create(segCol);
    lv_label_set_text(h.segmentValueLabel, "00:00");
    lv_obj_set_style_text_font(h.segmentValueLabel, &rd_font_barlow_700_38, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(h.segmentValueLabel, rd::ui::theme::accentColor(), LV_STATE_DEFAULT);

    lv_obj_t* segLabel = lv_label_create(segCol);
    lv_label_set_text(segLabel, "SEGMENT");
    lv_obj_set_style_text_font(segLabel, &rd_font_archivo_600_10, LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(segLabel, rd::ui::theme::hex(rd::ui::theme::color::TEXT_SECONDARY),
                                 LV_STATE_DEFAULT);
    lv_obj_set_style_text_letter_space(segLabel, 2, LV_STATE_DEFAULT);
    lv_obj_set_style_pad_top(segLabel, 4, LV_STATE_DEFAULT);

    h.group = lv_group_create();
    lv_group_add_obj(h.group, h.musicRow);  // only focusable target on this screen (play/pause)

    return h;
}

void update(Handles& h, const rd::ride::RideSnapshot& snap, const rd::weather::WeatherState& weather,
            const rd::music::MusicState& music) {
    const int zoneIdx = static_cast<int>(snap.zone);
    const lv_color_t zoneColor = rd::ui::theme::zoneColor(zoneIdx);

    char speedBuf[16];
    std::snprintf(speedBuf, sizeof(speedBuf), "%.1f", snap.speed);
    lv_label_set_text(h.speedLabel, speedBuf);
    lv_obj_set_style_text_color(h.speedLabel, zoneColor, LV_STATE_DEFAULT);

    const bool imperial = (snap.units == rd::ride::UnitSystem::Imperial);
    const char* speedUnit = imperial ? "MPH" : "KM/H";
    const char* zoneWord = rd::ride::speedZoneToString(snap.zone);
    char subBuf[64];
    std::snprintf(subBuf, sizeof(subBuf), "SPEED %s · #%06lX %s#", speedUnit,
                  static_cast<unsigned long>(lv_color_to_u32(zoneColor) & 0xFFFFFF), zoneWord);
    lv_label_set_text(h.speedSubLabel, subBuf);

    h.ring.setSpeed(snap.speed, imperial ? 28.0f : 45.0f, zoneColor);

    if (weather.hasData()) {
        const int cond = static_cast<int>(weather.current().condition);
        if (cond != h.lastWeatherCondition) {
            rebuildWeatherIcon(h, cond);
            h.lastWeatherCondition = cond;
        }
        char tempBuf[12];
        std::snprintf(tempBuf, sizeof(tempBuf), "%d°%s", weather.current().temperature, imperial ? "F" : "C");
        lv_label_set_text(h.tempLabel, tempBuf);
    }

    if (music.hasTrack()) {
        lv_label_set_text(h.musicTitleLabel, music.current().track.c_str());
    }

    const char* distUnit = imperial ? "MI" : "KM";
    char distBuf[16];
    std::snprintf(distBuf, sizeof(distBuf), "%.2f", snap.distanceRemaining);
    lv_label_set_text(h.distValueLabel, distBuf);
    char distUnitBuf[16];
    std::snprintf(distUnitBuf, sizeof(distUnitBuf), "DIST %s", distUnit);
    lv_label_set_text(h.distUnitLabel, distUnitBuf);

    char segBuf[8];
    const int32_t mm = snap.segmentElapsedSec / 60;
    const int32_t ss = snap.segmentElapsedSec % 60;
    std::snprintf(segBuf, sizeof(segBuf), "%02ld:%02ld", static_cast<long>(mm), static_cast<long>(ss));
    lv_label_set_text(h.segmentValueLabel, segBuf);
    lv_obj_set_style_text_color(h.segmentValueLabel, rd::ui::theme::accentColor(), LV_STATE_DEFAULT);
}

void setMusicPlayCallback(const Handles& h, void (*cb)()) {
    lv_obj_add_event_cb(
        h.musicRow,
        [](lv_event_t* e) {
            auto* fn = reinterpret_cast<void (*)()>(lv_event_get_user_data(e));
            if (fn) fn();
        },
        LV_EVENT_CLICKED, reinterpret_cast<void*>(cb));
}

}  // namespace rd::ui::screens::dashboard
