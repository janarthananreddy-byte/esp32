// main.cpp — wires every manager module together and starts the three
// FreeRTOS tasks (docs/ARCHITECTURE.md "Concurrency"). No business logic,
// no screen logic, no BLE parsing lives here -- this file only constructs
// singletons, wires their typed callbacks to each other, and pumps tasks.
//
// Cross-task state sharing: docs/ARCHITECTURE.md calls for
// QueueHandle_t/EventGroupHandle_t communication between tasks. This
// firmware uses a single coarse mutex (g_stateMutex) guarding a small
// shared-state struct instead of one queue per field -- a deliberate
// simplification given the actual update rates involved (sensorTask
// ~4Hz, bleTask notify ~1Hz, lvglTask reads ~10Hz for dynamic labels plus
// LVGL's own 60fps animation timers, which don't touch shared state at
// all). Each manager that can be mutated from more than one task
// (RideManager, BatteryMonitor, SettingsManager, and the
// weather/music/navigation state holders, which NimBLE's own internal
// host task writes into via GattServer's write callbacks) is only ever
// touched while holding g_stateMutex.
#include <Arduino.h>
#include <cstdio>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include <time.h>

#include "../include/config.h"
#include "battery/BatteryMonitor.h"
#include "battery/PowerManager.h"
#include "bluetooth/GattServer.h"
#include "bluetooth/codecs/RideDataCodec.h"
#include "display/DisplayDriver.h"
#include "display/InputDriver.h"
#include "display/LvglPort.h"
#include "gps/GpsDriver.h"
#include "music/MusicState.h"
#include "navigation/NavState.h"
#include "ota/OtaManager.h"
#include "ride/RideManager.h"
#include "sensor/SpeedSensor.h"
#include "settings/SettingsManager.h"
#include "storage/PrefsStore.h"
#include "storage/RideHistoryStore.h"
#include "ui/ui_manager.h"
#include "utils/Logger.h"
#include "weather/WeatherState.h"

namespace {
constexpr const char* TAG = "main";

// --- Manager singletons -----------------------------------------------------
rd::storage::PrefsStore g_prefs;
rd::storage::RideHistoryStore g_history;
rd::settings::SettingsManager g_settings(g_prefs);
rd::battery::BatteryMonitor g_battery;
rd::battery::PowerManager g_power;
rd::sensor::SpeedSensor g_speedSensor;
rd::gps::GpsDriver g_gps;
rd::ride::RideManager g_ride;
rd::bluetooth::GattServer g_gatt;
rd::ota::OtaManager g_ota;
rd::weather::WeatherState g_weather;
rd::music::MusicState g_music;
rd::navigation::NavState g_nav;

rd::display::DisplayDriver g_panel;
rd::display::InputDriver g_input;
rd::display::LvglPort g_lvgl;
rd::ui::UiManager g_ui;

SemaphoreHandle_t g_stateMutex;

// Notification toasts are one-shot events (not persistent state like
// weather/music/nav), so they're handed from the NimBLE task to lvglTask
// via a real FreeRTOS queue rather than a mutex-guarded "latest value"
// slot -- this is the one place docs/ARCHITECTURE.md's suggested
// QueueHandle_t pattern is used directly. Depth 4: a burst of
// notifications coalesces to "show the last few", which is acceptable for
// a toast UI (older undisplayed ones are simply dropped if the queue is
// full).
//
// FreeRTOS queues memcpy() their items, which is unsafe for a struct
// holding std::string (small-string-optimization can leave a copied
// string's internal pointer aimed at the source object's now-gone
// buffer) -- so the queued item is a fixed-size POD, not
// NotificationPayload directly.
struct NotificationQueueItem {
    rd::ble::codec::NotificationType type;
    char title[80];
    char body[120];
    int32_t id;
};
QueueHandle_t g_notificationQueue;

// --- Shared cross-task state (guarded by g_stateMutex) ----------------------
rd::ride::RideSnapshot g_latestSnapshot;
rd::ble::codec::BatteryStatus g_latestBattery;

uint32_t nowUnixSeconds() { return static_cast<uint32_t>(time(nullptr)); }

// ===========================================================================
// UI -> action wiring (all plain C-style callbacks, no user_data -- this
// is a single-instance firmware, see ui/ui_manager.cpp for the same
// pattern).
// ===========================================================================
// Set when a ride starts (lvglTask-only access, no mutex needed) so
// actionEndRide() can stamp RideSummary::startEpoch correctly.
uint32_t g_rideStartEpoch = 0;

void actionStartOrToggleRide() {
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    if (g_ride.state() == rd::ride::RideState::Idle) {
        // Seed the DIST countdown from the previous ride's distance, per
        // docs/DESIGN_SPEC.md's Start screen "LAST" summary implying the
        // dashboard's DIST stat counts down against it (see
        // ride/RideManager.h's setTargetDistanceKm doc comment).
        rd::ride::RideSummary last;
        if (g_prefs.loadLastRide(last)) {
            g_ride.setTargetDistanceKm(last.distanceKm);
        }
        g_ride.start();
        g_rideStartEpoch = nowUnixSeconds();
        g_ui.showDashboard();
    } else if (g_ride.state() == rd::ride::RideState::Riding) {
        g_ride.pause();
    } else if (g_ride.state() == rd::ride::RideState::Paused) {
        g_ride.resume();
    }
    xSemaphoreGive(g_stateMutex);
}

// Ends the current ride: persists a RideSummary to both the last-ride
// cache (storage/PrefsStore, feeds the Start screen's "LAST" line) and the
// append-only history log (storage/RideHistoryStore), rolls it into the
// lifetime odometer, then returns to the Start screen. Wired to a
// very-long-press of the main button while the Dashboard is active (see
// lvglTask below) -- docs/DESIGN_SPEC.md's Dashboard section doesn't
// specify an explicit "stop ride" control, so this is a firmware-side
// interpretation; docs/WIRING.md's "long-press = power toggle" is honored
// on every other screen instead (a ride in progress must never be
// interrupted by an accidental sleep).
void actionEndRide() {
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    rd::ride::RideSummary summary = g_ride.buildSummary(g_rideStartEpoch);
    g_ride.stop();
    xSemaphoreGive(g_stateMutex);

    if (summary.distanceKm > 0.0f || summary.durationSec > 0) {
        g_prefs.saveLastRide(summary);
        g_prefs.addToOdometer(summary.distanceKm);
        g_history.append(summary);
    }

    g_ui.showStart();
}

void actionMusicPlayToggle() {
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    const bool isPlaying = g_music.hasTrack() && g_music.current().isPlaying;
    xSemaphoreGive(g_stateMutex);
    g_music.sendCommand(isPlaying ? rd::ble::codec::MusicCommandAction::Pause
                                   : rd::ble::codec::MusicCommandAction::Play);
}

void actionSettingsRow(int rowIndex) {
    using rd::ui::screens::settings::ROW_BLUETOOTH;
    using rd::ui::screens::settings::ROW_BRIGHTNESS;
    using rd::ui::screens::settings::ROW_NIGHT_MODE;
    using rd::ui::screens::settings::ROW_UNITS;
    switch (rowIndex) {
        case ROW_BLUETOOTH: {
            g_ui.showBluetooth();
            break;
        }
        case ROW_BRIGHTNESS:
            g_ui.setBrightnessValue(g_settings.current().brightness);
            g_ui.showBrightness();
            break;
        case ROW_UNITS:
            g_ui.setUnitsSelected(g_settings.current().units);
            g_ui.showUnits();
            break;
        case ROW_NIGHT_MODE:
            g_ui.setNightModeSelected(g_settings.current().nightMode);
            g_ui.showNightMode();
            break;
        default:
            break;
    }
}

void actionBrightnessChanged(uint8_t pct) {
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    rd::ble::codec::SettingsData s = g_settings.current();
    s.brightness = pct;
    g_settings.set(s, millis());
    xSemaphoreGive(g_stateMutex);
    g_panel.setBacklightPercent(pct);
}

void actionUnitsSelected(rd::ride::UnitSystem units) {
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    rd::ble::codec::SettingsData s = g_settings.current();
    s.units = units;
    g_settings.set(s, millis());
    xSemaphoreGive(g_stateMutex);
    g_ui.setUnitsSelected(units);
}

void actionNightModeSelected(rd::ble::codec::NightMode mode) {
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    rd::ble::codec::SettingsData s = g_settings.current();
    s.nightMode = mode;
    g_settings.set(s, millis());
    xSemaphoreGive(g_stateMutex);
    g_ui.setNightModeSelected(mode);
}

void actionBluetoothRowTapped(int rowIndex) {
    // Today only the phone connection is a real bonded peer; a discovered
    // third-party sensor list (docs/FUTURE_EXTENSIONS.md "Multi-device
    // support") isn't implemented yet, so row taps beyond the phone entry
    // are no-ops until that lands.
    RD_LOGI(TAG, "BT row %d tapped", rowIndex);
}

void actionBluetoothRowForget(int rowIndex) {
    RD_LOGI(TAG, "BT row %d forget -- clearing bonds", rowIndex);
    NimBLEDevice::deleteAllBonds();
}

void wireUiCallbacks() {
    g_ui.onStartRideRequested(actionStartOrToggleRide);
    g_ui.onMusicPlayToggle(actionMusicPlayToggle);
    g_ui.onSettingsRowActivated(actionSettingsRow);
    g_ui.onBrightnessChanged(actionBrightnessChanged);
    g_ui.onUnitsSelected(actionUnitsSelected);
    g_ui.onNightModeSelected(actionNightModeSelected);
    g_ui.onBluetoothRowActivity(actionBluetoothRowTapped, actionBluetoothRowForget);
}

// ===========================================================================
// BLE -> module wiring
// ===========================================================================
void onSettingsWriteFromPhone(const std::string& json) {
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    g_settings.applyJsonWrite(json, millis());
    xSemaphoreGive(g_stateMutex);
}

// These three fire from NimBLE's own internal host task (via
// GattServer's characteristic write callbacks), not from bleTask's loop
// above -- so their state holders (weather/music/navigation, all touched
// from lvglTask/bleTask too) are guarded by g_stateMutex just like
// RideManager/SettingsManager.
void onWeatherWriteFromPhone(const rd::ble::codec::WeatherData& data) {
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    g_weather.apply(data);
    xSemaphoreGive(g_stateMutex);
}

void onMusicWriteFromPhone(const rd::ble::codec::NowPlaying& np) {
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    g_music.applyNowPlaying(np);
    xSemaphoreGive(g_stateMutex);
}

void onNavigationWriteFromPhone(const rd::ble::codec::NavState& nav) {
    // Only update the state holder here -- per docs/ARCHITECTURE.md's
    // concurrency rule, LVGL objects (the nav overlay banner) are only
    // ever touched from lvglTask, which picks this up in
    // refreshUiFromState() below.
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    g_nav.apply(nav);
    xSemaphoreGive(g_stateMutex);
}

void onNotificationWriteFromPhone(const rd::ble::codec::NotificationPayload& payload) {
    NotificationQueueItem item{};
    item.type = payload.type;
    std::snprintf(item.title, sizeof(item.title), "%s", payload.title.c_str());
    std::snprintf(item.body, sizeof(item.body), "%s", payload.body.c_str());
    item.id = payload.id;
    // Non-blocking: if the queue is momentarily full, drop rather than
    // stall the NimBLE host task.
    xQueueSend(g_notificationQueue, &item, 0);
}

void onOtaControlWriteFromPhone(const rd::ble::codec::OtaControlRequest& req) { g_ota.handleControl(req); }

void onOtaDataChunkFromPhone(const uint8_t* data, size_t len) { g_ota.handleDataChunk(data, len); }

void onOtaEvent(const rd::ble::codec::OtaControlEvent& event) {
    g_gatt.notifyOtaEvent(event);
    if (event.status == rd::ble::codec::OtaStatus::Success) {
        // Let the notify actually go out before rebooting into the new image.
        delay(500);
        esp_restart();
    }
}

void onMusicCommandFromDevice(rd::ble::codec::MusicCommandAction action, uint8_t value) {
    g_gatt.notifyMusicCommand(action, value);
}

void wireBleCallbacks() {
    g_gatt.onSettingsWrite(onSettingsWriteFromPhone);
    g_gatt.onWeatherWrite(onWeatherWriteFromPhone);
    g_gatt.onMusicWrite(onMusicWriteFromPhone);
    g_gatt.onNavigationWrite(onNavigationWriteFromPhone);
    g_gatt.onNotificationWrite(onNotificationWriteFromPhone);
    g_gatt.onOtaControlWrite(onOtaControlWriteFromPhone);
    g_gatt.onOtaDataChunk(onOtaDataChunkFromPhone);
    g_ota.onEvent(onOtaEvent);
    g_music.onCommand(onMusicCommandFromDevice);
}

// ===========================================================================
// lvglTask -- core 1, UI only.
// ===========================================================================
void refreshUiFromState(uint32_t nowMs) {
    xSemaphoreTake(g_stateMutex, portMAX_DELAY);
    rd::ride::RideSnapshot snap = g_latestSnapshot;
    rd::ble::codec::SettingsData settings = g_settings.current();
    rd::weather::WeatherState weatherCopy = g_weather;
    rd::music::MusicState musicCopy = g_music;
    rd::ble::codec::NavState navCopy = g_nav.current();
    xSemaphoreGive(g_stateMutex);

    time_t t = time(nullptr);
    struct tm tmNow;
    localtime_r(&t, &tmNow);
    g_ui.updateClock(tmNow.tm_hour, tmNow.tm_min);
    g_ui.updateNavOverlay(navCopy);

    switch (g_ui.current()) {
        case rd::ui::ScreenId::Start: {
            rd::ride::RideSummary last;
            const bool hasLast = g_prefs.loadLastRide(last);
            g_ui.updateStartSummary(hasLast, last.distanceKm, last.avgSpeedKmh, settings.units);
            if (weatherCopy.hasData()) {
                g_ui.updateStartStatus(weatherCopy.current().temperature,
                                        settings.units == rd::ride::UnitSystem::Imperial);
            }
            break;
        }
        case rd::ui::ScreenId::Dashboard:
            g_ui.updateDashboard(snap, weatherCopy, musicCopy);
            break;
        case rd::ui::ScreenId::Settings:
            g_ui.updateSettingsValues(settings);
            break;
        case rd::ui::ScreenId::Bluetooth: {
            // Today the only real bonded peer this firmware tracks is the
            // phone itself (see actionBluetoothRowTapped's comment --
            // third-party sensor scanning is a future extension). Surface
            // that single row so the screen isn't empty.
            const bool connected = g_gatt.hasConnectedClient();
            const rd::ui::DeviceRow rows[] = {
                {"Phone", connected ? rd::ui::DeviceConnState::Connected : rd::ui::DeviceConnState::Idle},
            };
            g_ui.updateBluetoothList(rows, 1, !connected, nullptr);
            break;
        }
        default:
            break;
    }

    (void)nowMs;
}

void lvglTask(void*) {
    g_panel.begin();
    g_panel.setBacklightPercent(g_settings.current().brightness);
    g_input.begin();
    g_lvgl.begin(g_panel, g_input);
    g_ui.begin(g_lvgl);
    wireUiCallbacks();

    const uint32_t bootStartMs = millis();
    bool bootAdvanced = false;

    uint32_t lastUiUpdateMs = 0;
    for (;;) {
        const uint32_t now = millis();
        g_input.poll(now);
        g_lvgl.pump(now);

        if (g_input.consumeVeryLongPress()) {
            if (g_ui.current() == rd::ui::ScreenId::Dashboard) {
                // A ride is active -- long-press ends the ride instead of
                // sleeping (see actionEndRide()'s doc comment).
                RD_LOGI(TAG, "long press on Dashboard -- ending ride");
                actionEndRide();
            } else {
                RD_LOGI(TAG, "power toggle (long press)");
                g_panel.setBacklightPercent(0);
                g_panel.sleep();
                g_power.enterDeepSleep();  // does not return
            }
        }

        if (!bootAdvanced && (now - bootStartMs) >= 1500) {
            bootAdvanced = true;
            g_ui.showStart();
        }

        NotificationQueueItem toastItem;
        if (xQueueReceive(g_notificationQueue, &toastItem, 0) == pdTRUE) {
            rd::ble::codec::NotificationPayload payload;
            payload.type = toastItem.type;
            payload.title = toastItem.title;
            payload.body = toastItem.body;
            payload.id = toastItem.id;
            g_ui.showNotificationToast(payload);
        }

        if (now - lastUiUpdateMs >= 100) {
            lastUiUpdateMs = now;
            refreshUiFromState(now);
        }

        vTaskDelay(pdMS_TO_TICKS(16));
    }
}

// ===========================================================================
// sensorTask -- core 0, speed + battery polling, RideManager updates.
// ===========================================================================
void sensorTask(void*) {
    g_speedSensor.begin();
    g_battery.begin();
    if (features::GPS_ENABLED) g_gps.begin();

    uint32_t lastTickMs = millis();
    for (;;) {
        const uint32_t now = millis();
        const uint32_t dtMs = now - lastTickMs;
        lastTickMs = now;

        float speedKmh = g_speedSensor.sampleSpeedKmh(now);
        if (features::GPS_ENABLED) {
            g_gps.poll();
            if (g_gps.hasSignal()) speedKmh = g_gps.sampleSpeedKmh(now);
        }
        g_battery.update();

        xSemaphoreTake(g_stateMutex, portMAX_DELAY);
        const bool kmCrossed = g_ride.update(speedKmh, dtMs);
        const auto units = g_settings.current().units;
        g_latestSnapshot = g_ride.buildSnapshot(units, nowUnixSeconds());
        g_latestBattery = g_battery.snapshot();
        g_power.update(now, g_latestBattery.level, g_ride.state() == rd::ride::RideState::Riding);
        xSemaphoreGive(g_stateMutex);

        if (kmCrossed && features::BUZZER_ENABLED) {
            // Two-tone chime per docs/DESIGN_SPEC.md dashboard "Behavior":
            // sine 880Hz then 1320Hz, 0.18s apart. `tone()` on a piezo pin
            // is a coarse but adequate stand-in for the spec's exponential-
            // decay envelope, which needs a DAC/PWM amplitude ramp this
            // simple buzzer driver doesn't attempt.
            tone(pins::BUZZER_PIEZO, 880, 160);
            delay(180);
            tone(pins::BUZZER_PIEZO, 1320, 160);
        }

        vTaskDelay(pdMS_TO_TICKS(250));
    }
}

// ===========================================================================
// bleTask -- core 0, NimBLE host + periodic notifies + settings debounce.
// ===========================================================================
void bleTask(void*) {
    g_gatt.begin();
    wireBleCallbacks();
    rd::ota::OtaManager::confirmHealthyBoot();

    uint32_t lastRideNotifyMs = 0;
    uint32_t lastBatteryNotifyMs = 0;
    uint8_t lastNotifiedBatteryLevel = 255;
    bool lastNotifiedCharging = false;

    for (;;) {
        const uint32_t now = millis();

        xSemaphoreTake(g_stateMutex, portMAX_DELAY);
        g_settings.tick(now);
        const rd::ride::RideSnapshot snap = g_latestSnapshot;
        const rd::ble::codec::BatteryStatus battery = g_latestBattery;
        const rd::weather::WeatherState weatherCopy = g_weather;
        const rd::music::MusicState musicCopy = g_music;
        xSemaphoreGive(g_stateMutex);

        // Ride Data: 1Hz while riding (docs/BLE_PROTOCOL.md §4).
        if (snap.state != rd::ride::RideState::Idle && (now - lastRideNotifyMs) >= 1000 &&
            g_gatt.hasConnectedClient()) {
            lastRideNotifyMs = now;
            rd::ble::codec::RideDataExtras extras;
            extras.battery = battery.level;
            extras.temperature = weatherCopy.hasData() ? weatherCopy.current().temperature : 0;
            extras.weather =
                weatherCopy.hasData() ? rd::ble::codec::weatherConditionToString(weatherCopy.current().condition) : "";
            extras.music = musicCopy.hasTrack() ? musicCopy.current().track : "";
            extras.artist = musicCopy.hasTrack() ? musicCopy.current().artist : "";
            const std::string json = rd::ble::codec::encodeRideData(snap, extras);
            g_gatt.notifyRideData(json);
        }

        // Battery: on >=1% change or charge-state flip, min interval 5s.
        const int levelDelta = static_cast<int>(battery.level) - static_cast<int>(lastNotifiedBatteryLevel);
        const bool chargeFlipped = battery.charging != lastNotifiedCharging;
        if ((abs(levelDelta) >= 1 || chargeFlipped) && (now - lastBatteryNotifyMs) >= 5000 &&
            g_gatt.hasConnectedClient()) {
            lastBatteryNotifyMs = now;
            lastNotifiedBatteryLevel = battery.level;
            lastNotifiedCharging = battery.charging;
            g_gatt.notifyBattery(battery);
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    RD_LOGI(TAG, "RideDial firmware %s booting", fw::VERSION);

    g_stateMutex = xSemaphoreCreateMutex();
    g_notificationQueue = xQueueCreate(4, sizeof(NotificationQueueItem));

    g_prefs.begin();
    g_history.begin();
    g_settings.begin();
    g_settings.onChanged([](const rd::ble::codec::SettingsData& s) {
        g_gatt.notifySettings(s);
        g_power.updateTimeouts(s.autoSleepSec, s.screenTimeoutSec);
    });
    g_power.updateTimeouts(g_settings.current().autoSleepSec, g_settings.current().screenTimeoutSec);

    // lvglTask pinned to core 1 (UI only); bleTask + sensorTask on core 0.
    xTaskCreatePinnedToCore(lvglTask, "lvglTask", 8192, nullptr, 3, nullptr, 1);
    xTaskCreatePinnedToCore(sensorTask, "sensorTask", 4096, nullptr, 2, nullptr, 0);
    xTaskCreatePinnedToCore(bleTask, "bleTask", 8192, nullptr, 2, nullptr, 0);
}

void loop() {
    // Intentionally near-empty -- all work happens in the FreeRTOS tasks
    // started from setup() (docs/ARCHITECTURE.md: "main.cpp ... NOT
    // business logic").
    vTaskDelay(pdMS_TO_TICKS(1000));
}
