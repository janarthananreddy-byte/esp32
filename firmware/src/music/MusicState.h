// Holds the latest "now playing" state (docs/BLE_PROTOCOL.md §3.4) and
// dispatches device-originated commands (button presses) to be relayed to
// the phone via the same characteristic's notify path.
#pragma once

#include <functional>

#include "../bluetooth/codecs/MusicCodec.h"

namespace rd::music {

using CommandSink = std::function<void(rd::ble::codec::MusicCommandAction action, uint8_t volumeValue)>;

class MusicState {
public:
    void applyNowPlaying(const rd::ble::codec::NowPlaying& np) {
        nowPlaying_ = np;
        hasTrack_ = true;
    }

    bool hasTrack() const { return hasTrack_; }
    const rd::ble::codec::NowPlaying& current() const { return nowPlaying_; }

    // Wired to bluetooth/GattServer's notify() for the Music Control
    // characteristic; called by the dashboard's play/pause button (docs/
    // DESIGN_SPEC.md dashboard music row) and any physical media buttons.
    void onCommand(CommandSink sink) { sink_ = std::move(sink); }

    void sendCommand(rd::ble::codec::MusicCommandAction action, uint8_t volumeValue = 0) {
        if (sink_) sink_(action, volumeValue);
    }

private:
    rd::ble::codec::NowPlaying nowPlaying_;
    bool hasTrack_ = false;
    CommandSink sink_;
};

}  // namespace rd::music
