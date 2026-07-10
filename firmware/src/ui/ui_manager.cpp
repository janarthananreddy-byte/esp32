#include "ui_manager.h"

#include "screens/BootScreen.h"
#include "theme/Theme.h"

namespace rd::ui {

namespace {
// UiManager is a single-instance module (one physical screen, one UI) --
// this lets the subscreens' "back" navigation (wired below with plain
// C-style function pointers, matching every other screen callback in this
// codebase) reach back into the manager without every screen needing a
// `void* user_data` parameter threaded through.
UiManager* s_instance = nullptr;

void backToSettings() {
    if (s_instance) s_instance->showSettings();
}
}  // namespace

void UiManager::begin(rd::display::LvglPort& lvglPort) {
    lvglPort_ = &lvglPort;
    s_instance = this;

    rd::ui::theme::init();

    bootScreen_ = rd::ui::screens::boot::create();
    start_ = rd::ui::screens::start::create();
    dashboard_ = rd::ui::screens::dashboard::create();
    settings_ = rd::ui::screens::settings::create();
    brightness_ = rd::ui::screens::brightness::create();
    units_ = rd::ui::screens::units::create();
    nightMode_ = rd::ui::screens::nightmode::create();
    bluetooth_ = rd::ui::screens::bluetooth::create();
    navOverlay_ = rd::ui::screens::navoverlay::create();
    toast_ = rd::ui::screens::notificationtoast::create();

    rd::ui::screens::brightness::setBackCallback(brightness_, backToSettings);
    rd::ui::screens::units::setBackCallback(units_, backToSettings);
    rd::ui::screens::nightmode::setBackCallback(nightMode_, backToSettings);

    lv_screen_load(bootScreen_);
    current_ = ScreenId::Boot;
}

void UiManager::navigateTo(ScreenId id, lv_obj_t* screenObj, lv_group_t* group, bool fade) {
    current_ = id;
    if (lvglPort_) lvglPort_->setActiveGroup(group);
    if (fade) {
        lv_screen_load_anim(screenObj, LV_SCR_LOAD_ANIM_FADE_ON, 400, 0, false);
    } else {
        lv_screen_load(screenObj);
    }
}

void UiManager::showBoot() { navigateTo(ScreenId::Boot, bootScreen_, nullptr, false); }
void UiManager::showStart() { navigateTo(ScreenId::Start, start_.screen, start_.group, true); }
void UiManager::showDashboard() {
    navigateTo(ScreenId::Dashboard, dashboard_.screen, dashboard_.group, true);
}
void UiManager::showSettings() {
    navigateTo(ScreenId::Settings, settings_.screen, settings_.group, false);
}
void UiManager::showBrightness() {
    navigateTo(ScreenId::Brightness, brightness_.screen, brightness_.group, false);
}
void UiManager::showUnits() { navigateTo(ScreenId::Units, units_.screen, units_.group, false); }
void UiManager::showNightMode() {
    navigateTo(ScreenId::NightMode, nightMode_.screen, nightMode_.group, false);
}
void UiManager::showBluetooth() {
    navigateTo(ScreenId::Bluetooth, bluetooth_.screen, bluetooth_.group, false);
}

void UiManager::updateClock(int hour24, int minute) {
    rd::ui::screens::start::setClock(start_, hour24, minute);
    lv_label_set_text_fmt(dashboard_.clockLabel, "%02d:%02d", hour24, minute);
}

void UiManager::updateDashboard(const rd::ride::RideSnapshot& snap, const rd::weather::WeatherState& weather,
                                 const rd::music::MusicState& music) {
    rd::ui::screens::dashboard::update(dashboard_, snap, weather, music);
}

void UiManager::updateStartSummary(bool hasLastRide, float lastDistance, float lastAvgSpeed,
                                    rd::ride::UnitSystem units) {
    rd::ui::screens::start::setLastRideSummary(start_, hasLastRide, lastDistance, lastAvgSpeed, units);
}

void UiManager::updateStartStatus(int temperature, bool imperial) {
    rd::ui::screens::start::setTemp(start_, temperature, imperial);
}

void UiManager::updateSettingsValues(const rd::ble::codec::SettingsData& settings) {
    rd::ui::screens::settings::update(settings_, settings);
}

void UiManager::updateBluetoothList(const DeviceRow* rows, size_t count, bool scanning,
                                     const char* connectingName) {
    rd::ui::screens::bluetooth::update(bluetooth_, rows, count, scanning, connectingName);
}

void UiManager::updateNavOverlay(const rd::ble::codec::NavState& nav) {
    rd::ui::screens::navoverlay::update(navOverlay_, nav);
}

void UiManager::showNotificationToast(const rd::ble::codec::NotificationPayload& payload) {
    rd::ui::screens::notificationtoast::show(toast_, payload);
}

void UiManager::setBrightnessValue(uint8_t pct) { rd::ui::screens::brightness::setValue(brightness_, pct); }
void UiManager::setUnitsSelected(rd::ride::UnitSystem units) {
    rd::ui::screens::units::setSelected(units_, units);
}
void UiManager::setNightModeSelected(rd::ble::codec::NightMode mode) {
    rd::ui::screens::nightmode::setSelected(nightMode_, mode);
}

void UiManager::onStartRideRequested(void (*cb)()) { rd::ui::screens::start::setStartCallback(start_, cb); }
void UiManager::onMusicPlayToggle(void (*cb)()) {
    rd::ui::screens::dashboard::setMusicPlayCallback(dashboard_, cb);
}
void UiManager::onSettingsRowActivated(void (*cb)(int)) {
    rd::ui::screens::settings::setRowCallback(settings_, cb);
}
void UiManager::onBluetoothRowActivity(void (*tapCb)(int), void (*forgetCb)(int)) {
    rd::ui::screens::bluetooth::setRowCallback(bluetooth_, tapCb, forgetCb);
}
void UiManager::onBrightnessChanged(void (*cb)(uint8_t)) {
    rd::ui::screens::brightness::setChangedCallback(brightness_, cb);
}
void UiManager::onUnitsSelected(void (*cb)(rd::ride::UnitSystem)) {
    rd::ui::screens::units::setSelectCallback(units_, cb);
}
void UiManager::onNightModeSelected(void (*cb)(rd::ble::codec::NightMode)) {
    rd::ui::screens::nightmode::setSelectCallback(nightMode_, cb);
}

}  // namespace rd::ui
