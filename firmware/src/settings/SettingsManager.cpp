#include "SettingsManager.h"

#include "../utils/Logger.h"

namespace rd::settings {

void SettingsManager::begin() {
    if (!store_.loadSettings(data_)) {
        RD_LOGI("SettingsManager", "no persisted settings, using defaults");
        data_ = rd::ble::codec::SettingsData{};
    }
}

bool SettingsManager::applyJsonWrite(const std::string& jsonText, uint32_t nowMs) {
    rd::ble::codec::SettingsData attempt = data_;
    if (!rd::ble::codec::decodeMergeSettings(jsonText, attempt)) {
        RD_LOGW("SettingsManager", "dropped malformed Settings write");
        return false;
    }
    data_ = attempt;
    dirty_ = true;
    lastChangeMs_ = nowMs;
    return true;
}

void SettingsManager::set(const rd::ble::codec::SettingsData& newData, uint32_t nowMs) {
    data_ = newData;
    dirty_ = true;
    lastChangeMs_ = nowMs;
}

void SettingsManager::tick(uint32_t nowMs) {
    if (!dirty_) return;
    if (nowMs - lastChangeMs_ < DEBOUNCE_MS) return;  // still settling

    dirty_ = false;
    store_.saveSettings(data_);
    if (changedCb_) changedCb_(data_);
}

}  // namespace rd::settings
