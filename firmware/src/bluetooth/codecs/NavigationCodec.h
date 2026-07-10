// Navigation codec — docs/BLE_PROTOCOL.md §3.5. Write only, Phone->Device.
#pragma once

#include <cstdint>
#include <string>

namespace rd::ble::codec {

enum class NavTurn { Left, Right, SlightLeft, SlightRight, UTurn, Straight, Arrive };

struct NavState {
    bool active = false;
    NavTurn nextTurn = NavTurn::Straight;
    uint32_t distanceM = 0;
    std::string street;
    std::string eta;         // "HH:MM" string as sent by phone, displayed verbatim
    uint32_t etaMinutes = 0;
};

inline const char* navTurnToString(NavTurn t) {
    switch (t) {
        case NavTurn::Left: return "left";
        case NavTurn::Right: return "right";
        case NavTurn::SlightLeft: return "slight_left";
        case NavTurn::SlightRight: return "slight_right";
        case NavTurn::UTurn: return "uturn";
        case NavTurn::Straight: return "straight";
        case NavTurn::Arrive: return "arrive";
    }
    return "straight";
}

inline bool navTurnFromString(const std::string& s, NavTurn& out) {
    if (s == "left") { out = NavTurn::Left; return true; }
    if (s == "right") { out = NavTurn::Right; return true; }
    if (s == "slight_left") { out = NavTurn::SlightLeft; return true; }
    if (s == "slight_right") { out = NavTurn::SlightRight; return true; }
    if (s == "uturn") { out = NavTurn::UTurn; return true; }
    if (s == "straight") { out = NavTurn::Straight; return true; }
    if (s == "arrive") { out = NavTurn::Arrive; return true; }
    return false;
}

// Parses a Navigation write. `{"active": false}` (per §3.5) is valid and
// clears the overlay -- other fields are left at their previous values in
// `out` when active=false since the UI won't render them anyway.
bool decodeNavigation(const std::string& jsonText, NavState& out);

}  // namespace rd::ble::codec
