// Shared types produced by RideManager and consumed by both the LVGL
// dashboard screen and the BLE Ride Data characteristic codec — the single
// typed struct docs/ARCHITECTURE.md calls out ("RideManager publishes a
// RideSnapshot struct that both ui/screens/dashboard and bluetooth
// consume, never global mutable state reached into directly").
#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace rd::ride {

enum class RideState { Idle, Riding, Paused };

inline const char* rideStateToString(RideState s) {
    switch (s) {
        case RideState::Idle: return "idle";
        case RideState::Riding: return "riding";
        case RideState::Paused: return "paused";
    }
    return "idle";
}

// Speed zones per docs/DESIGN_SPEC.md token table. Thresholds are always
// evaluated against the CANONICAL km/h speed, never the display-unit
// converted value (the mph thresholds in the spec are just the km/h
// thresholds rounded after conversion, not an independent scale).
enum class SpeedZone { Easy, Steady, Fast };

inline const char* speedZoneToString(SpeedZone z) {
    switch (z) {
        case SpeedZone::Easy: return "EASY";
        case SpeedZone::Steady: return "STEADY";
        case SpeedZone::Fast: return "FAST";
    }
    return "EASY";
}

inline SpeedZone classifySpeedZone(float speedKmh) {
    if (speedKmh <= 18.0f) return SpeedZone::Easy;
    if (speedKmh <= 25.0f) return SpeedZone::Steady;
    return SpeedZone::Fast;
}

enum class UnitSystem { Metric, Imperial };

inline const char* unitSystemToString(UnitSystem u) {
    return u == UnitSystem::Metric ? "metric" : "imperial";
}

constexpr float KM_TO_MI = 0.621371f;
constexpr float MI_TO_KM = 1.0f / KM_TO_MI;

// A ride-metrics snapshot already converted into a specific display unit
// system (see RideManager::buildSnapshot). Optional fields serialize to
// JSON `null` when unset, per docs/BLE_PROTOCOL.md §3.3 / FUTURE_EXTENSIONS
// (cadence/heartRate/elevationM reserved until real sensors exist).
struct RideSnapshot {
    RideState state = RideState::Idle;
    UnitSystem units = UnitSystem::Metric;

    float speed = 0.0f;               // current, in `units`
    float avgSpeed = 0.0f;            // in `units`
    float maxSpeed = 0.0f;            // in `units`
    float distance = 0.0f;            // in `units` (km or mi)
    float distanceRemaining = 0.0f;   // in `units`; 0 when no target distance set

    uint32_t tripTimeSec = 0;         // wall-clock since start(), excludes time spent Idle
    uint32_t movingTimeSec = 0;       // subset of tripTimeSec where speed > 0
    uint32_t segmentElapsedSec = 0;   // seconds since the last whole-km/mi crossing
    uint32_t calories = 0;

    std::optional<float> cadence;      // rpm — reserved, null until a cadence sensor exists
    std::optional<uint16_t> heartRate; // bpm — reserved, null until a HR sensor exists
    std::optional<float> elevationM;   // meters — reserved, null until an altimeter exists

    SpeedZone zone = SpeedZone::Easy;
    uint32_t lastKmCrossed = 0;        // whole units (km or mi) crossed so far this ride

    uint32_t timestamp = 0;            // unix seconds, set by caller (RTC not owned by RideManager)
};

// Summary persisted to ride history on ride completion (storage/RideHistoryStore).
struct RideSummary {
    uint32_t startEpoch = 0;
    float distanceKm = 0.0f;
    float avgSpeedKmh = 0.0f;
    float maxSpeedKmh = 0.0f;
    uint32_t durationSec = 0;
    uint32_t calories = 0;
};

}  // namespace rd::ride
