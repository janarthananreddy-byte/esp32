// Music Control codec — docs/BLE_PROTOCOL.md §3.4. Bidirectional:
//  - "nowPlaying" shape: Read response + Device<->Phone (phone writes its
//    player state; firmware also serves the same shape on Read/Notify so a
//    freshly-connected phone can pull current state).
//  - "command" shape: Device->Phone only, notified when a physical button
//    on the device is pressed (play/pause/next/previous/volume).
#pragma once

#include <cstdint>
#include <string>

namespace rd::ble::codec {

struct NowPlaying {
    std::string track;
    std::string artist;
    std::string album;
    bool isPlaying = false;
    uint8_t volume = 0;       // 0-100
    std::string source;        // "spotify" | "apple_music" | "youtube_music" | "phone"
};

enum class MusicCommandAction { Play, Pause, Next, Previous, Volume };

inline const char* musicCommandActionToString(MusicCommandAction a) {
    switch (a) {
        case MusicCommandAction::Play: return "play";
        case MusicCommandAction::Pause: return "pause";
        case MusicCommandAction::Next: return "next";
        case MusicCommandAction::Previous: return "previous";
        case MusicCommandAction::Volume: return "volume";
    }
    return "play";
}

// {"type":"nowPlaying","track":"...","artist":"...","album":"...","isPlaying":true,"volume":70,"source":"spotify"}
std::string encodeNowPlaying(const NowPlaying& np);

// Parses a "nowPlaying"-shaped payload (written by the phone, or read back
// by firmware). Returns false (leaving `out` untouched) on malformed JSON
// or a `type` other than "nowPlaying" — per BLE_PROTOCOL §5, malformed
// writes are dropped and logged, not error-raised to the GATT stack.
bool decodeNowPlaying(const std::string& jsonText, NowPlaying& out);

// {"type":"command","action":"play"}  or  {"type":"command","action":"volume","value":60}
std::string encodeMusicCommand(MusicCommandAction action, uint8_t volumeValue = 0);

}  // namespace rd::ble::codec
