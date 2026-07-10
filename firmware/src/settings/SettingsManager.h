// SettingsManager — owns the live SettingsData (docs/BLE_PROTOCOL.md §3.6),
// persists it via storage/PrefsStore, and debounces change notifications
// (250ms, per BLE_PROTOCOL.md §4 "Settings: on any change, debounced
// 250ms") so a burst of writes (e.g. a slider being dragged) collapses
// into one NVS write + one BLE notify instead of one per tick.
//
// This is the "extended settings object" docs/BLE_PROTOCOL.md §3.8 points
// to for `notificationTypesEnabled` — the actual field lives in
// bluetooth/codecs/SettingsCodec.h::SettingsData; this header just wraps it
// with persistence + change plumbing.
#pragma once

#include <functional>

#include "../bluetooth/codecs/SettingsCodec.h"
#include "../storage/PrefsStore.h"

namespace rd::settings {

using SettingsChangedCallback = std::function<void(const rd::ble::codec::SettingsData&)>;

class SettingsManager {
public:
    explicit SettingsManager(rd::storage::PrefsStore& store) : store_(store) {}

    // Loads persisted settings (or leaves defaults if none saved yet).
    void begin();

    const rd::ble::codec::SettingsData& current() const { return data_; }

    // Applies a partial/full JSON write from the BLE Settings
    // characteristic (Phone->Device direction). Marks dirty for debounced
    // persist + notify; does NOT synchronously notify (see tick()).
    // `nowMs` is the caller's monotonic clock (millis()).
    bool applyJsonWrite(const std::string& jsonText, uint32_t nowMs);

    // Applies a full struct update from firmware-side UI (e.g. the
    // Brightness/Units/NightMode subscreens writing a single field).
    void set(const rd::ble::codec::SettingsData& newData, uint32_t nowMs);

    // Call frequently (e.g. every loop of bleTask, ~50-100ms resolution).
    // `nowMs` is the caller's monotonic clock (millis()); flushes to
    // storage + fires the notify callback once 250ms has elapsed since the
    // last change with no further changes in between.
    void tick(uint32_t nowMs);

    // Fired once per debounced settle, with the full merged object — the
    // BLE layer wires this straight to a characteristic notify to all
    // connected clients (bluetooth/GattServer).
    void onChanged(SettingsChangedCallback cb) { changedCb_ = std::move(cb); }

private:
    rd::storage::PrefsStore& store_;
    rd::ble::codec::SettingsData data_;
    SettingsChangedCallback changedCb_;

    bool dirty_ = false;
    uint32_t lastChangeMs_ = 0;
    static constexpr uint32_t DEBOUNCE_MS = 250;
};

}  // namespace rd::settings
