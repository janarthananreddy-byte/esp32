// Holds the latest Navigation overlay state pushed from the phone
// (docs/BLE_PROTOCOL.md §3.5), consumed by ui/screens/NavOverlay.
#pragma once

#include "../bluetooth/codecs/NavigationCodec.h"

namespace rd::navigation {

class NavState {
public:
    void apply(const rd::ble::codec::NavState& state) { state_ = state; }

    bool isActive() const { return state_.active; }
    const rd::ble::codec::NavState& current() const { return state_; }

private:
    rd::ble::codec::NavState state_;
};

}  // namespace rd::navigation
