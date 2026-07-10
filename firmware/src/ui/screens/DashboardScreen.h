// Ride Dashboard screen — docs/DESIGN_SPEC.md #3 (canonical main screen).
#pragma once

#include <lvgl.h>

#include "../../music/MusicState.h"
#include "../../ride/RideTypes.h"
#include "../../weather/WeatherState.h"
#include "../widgets/SpeedRing.h"

namespace rd::ui::screens::dashboard {

struct Handles {
    lv_obj_t* screen = nullptr;
    rd::ui::widgets::SpeedRing ring;

    lv_obj_t* weatherIconSlot = nullptr;  // re-created per weather condition change
    lv_obj_t* tempLabel = nullptr;
    lv_obj_t* clockLabel = nullptr;

    lv_obj_t* speedLabel = nullptr;
    lv_obj_t* speedSubLabel = nullptr;  // "SPEED {UNIT} · " + colored zone word (recolor)

    lv_obj_t* musicRow = nullptr;
    lv_obj_t* musicTitleLabel = nullptr;

    lv_obj_t* distValueLabel = nullptr;
    lv_obj_t* distUnitLabel = nullptr;
    lv_obj_t* segmentValueLabel = nullptr;

    lv_group_t* group = nullptr;
    lv_obj_t* musicPlayButton = nullptr;

    // Tracks the last-rendered weather condition so the icon is only
    // rebuilt (not every frame) when it actually changes.
    int lastWeatherCondition = -1;
};

Handles create();

void update(Handles& h, const rd::ride::RideSnapshot& snap, const rd::weather::WeatherState& weather,
            const rd::music::MusicState& music);

void setMusicPlayCallback(const Handles& h, void (*cb)());

}  // namespace rd::ui::screens::dashboard
