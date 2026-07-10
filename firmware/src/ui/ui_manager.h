// ui_manager — screen stack/navigation + transition animations
// (docs/ARCHITECTURE.md). Owns the one instance of each screen (created
// once at startup) and switches which is loaded via lv_screen_load_anim.
// Also re-points LvglPort's encoder indev group at whichever screen is now
// active (see display/InputDriver.h for why encoder-group navigation is
// used instead of touch).
#pragma once

#include <lvgl.h>

#include "../bluetooth/codecs/NavigationCodec.h"
#include "../bluetooth/codecs/NotificationCodec.h"
#include "../bluetooth/codecs/SettingsCodec.h"
#include "../display/LvglPort.h"
#include "../music/MusicState.h"
#include "../ride/RideTypes.h"
#include "../weather/WeatherState.h"
#include "screens/BluetoothScreen.h"
#include "screens/BrightnessScreen.h"
#include "screens/DashboardScreen.h"
#include "screens/NavOverlay.h"
#include "screens/NightModeScreen.h"
#include "screens/NotificationToast.h"
#include "screens/SettingsScreen.h"
#include "screens/StartScreen.h"
#include "screens/UnitsScreen.h"

namespace rd::ui {

enum class ScreenId { Boot, Start, Dashboard, Settings, Brightness, Units, NightMode, Bluetooth };

// A discovered/paired BLE peer shown on the Bluetooth screen (docs/
// DESIGN_SPEC.md #5). Populated by bluetooth/GattServer's bonding state
// (real central-role scanning of third-party sensors is a future
// extension per docs/FUTURE_EXTENSIONS.md "Multi-device support" -- today
// this list reflects the phone connection plus any bonded accessory
// placeholders the product wants to surface).
enum class DeviceConnState { Idle, Connecting, Connected };
struct DeviceRow {
    const char* name;
    DeviceConnState state;
};

class UiManager {
public:
    // Creates every screen up front (all hidden except Boot) and wires the
    // subscreens' internal "back" navigation to Settings.
    void begin(rd::display::LvglPort& lvglPort);

    void showBoot();
    void showStart();
    void showDashboard();
    void showSettings();
    void showBrightness();
    void showUnits();
    void showNightMode();
    void showBluetooth();

    ScreenId current() const { return current_; }

    // --- Per-frame/per-event data pushes -------------------------------------
    void updateClock(int hour24, int minute);
    void updateDashboard(const rd::ride::RideSnapshot& snap, const rd::weather::WeatherState& weather,
                          const rd::music::MusicState& music);
    void updateStartSummary(bool hasLastRide, float lastDistance, float lastAvgSpeed,
                             rd::ride::UnitSystem units);
    void updateStartStatus(int temperature, bool imperial);
    void updateSettingsValues(const rd::ble::codec::SettingsData& settings);
    void updateBluetoothList(const DeviceRow* rows, size_t count, bool scanning, const char* connectingName);
    void updateNavOverlay(const rd::ble::codec::NavState& nav);
    void showNotificationToast(const rd::ble::codec::NotificationPayload& payload);
    void setBrightnessValue(uint8_t pct);
    void setUnitsSelected(rd::ride::UnitSystem units);
    void setNightModeSelected(rd::ble::codec::NightMode mode);

    // --- Interaction callbacks ------------------------------------------------
    void onStartRideRequested(void (*cb)());
    void onMusicPlayToggle(void (*cb)());
    void onSettingsRowActivated(void (*cb)(int rowIndex));
    // Bluetooth rows need both callbacks wired in one call (see
    // widgets/ListRow + screens::bluetooth::setRowCallback, which attaches
    // click and long-press handlers together).
    void onBluetoothRowActivity(void (*tapCb)(int rowIndex), void (*forgetCb)(int rowIndex));
    void onBrightnessChanged(void (*cb)(uint8_t pct));
    void onUnitsSelected(void (*cb)(rd::ride::UnitSystem));
    void onNightModeSelected(void (*cb)(rd::ble::codec::NightMode));

private:
    rd::display::LvglPort* lvglPort_ = nullptr;
    ScreenId current_ = ScreenId::Boot;

    lv_obj_t* bootScreen_ = nullptr;
    rd::ui::screens::start::Handles start_;
    rd::ui::screens::dashboard::Handles dashboard_;
    rd::ui::screens::settings::Handles settings_;
    rd::ui::screens::brightness::Handles brightness_;
    rd::ui::screens::units::Handles units_;
    rd::ui::screens::nightmode::Handles nightMode_;
    rd::ui::screens::bluetooth::Handles bluetooth_;
    rd::ui::screens::navoverlay::Handles navOverlay_;
    rd::ui::screens::notificationtoast::Handles toast_;

    void navigateTo(ScreenId id, lv_obj_t* screenObj, lv_group_t* group, bool fade);
};

}  // namespace rd::ui
