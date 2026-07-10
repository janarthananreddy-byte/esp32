// RideManager — pure-logic ride state machine + metrics computation.
//
// Deliberately hardware-free: it never reads a GPIO, ADC, or the RTC
// directly. Callers (sensorTask in main.cpp, or gps/) push speed samples in
// via update(); callers push wall-clock time in via update()'s dtMs and an
// externally-supplied unix timestamp for snapshot stamping. This keeps the
// class constructible and testable under the `native` PlatformIO env with
// no Arduino/ESP-IDF headers (see test/test_ride_manager).
#pragma once

#include <cstdint>

#include "RideTypes.h"

namespace rd::ride {

// Simple speed-band MET table for calorie estimation. Firmware-local
// constant (rider weight is not part of the BLE Settings contract in
// BLE_PROTOCOL.md §3.6 today; see FUTURE_EXTENSIONS.md's guidance that new
// fields are additive, so this can become a Settings field later without
// breaking the wire format).
constexpr float DEFAULT_RIDER_WEIGHT_KG = 75.0f;

class RideManager {
public:
    explicit RideManager(float riderWeightKg = DEFAULT_RIDER_WEIGHT_KG)
        : riderWeightKg_(riderWeightKg) {}

    // --- State transitions -------------------------------------------------
    void start();               // Idle/Paused -> Riding, resets ride counters
    void pause();                // Riding -> Paused
    void resume();                // Paused -> Riding
    void stop();                   // any -> Idle (caller should persist a
                                    // RideSummary via buildSummary() first)

    RideState state() const { return state_; }

    // Optional target distance for the DIST countdown stat (e.g. seeded
    // from the previous ride's distance, or a route goal pushed later).
    // Canonical km. 0 = no target (distanceRemaining reports 0).
    void setTargetDistanceKm(float km) { targetDistanceKm_ = km < 0 ? 0 : km; }

    // --- Per-tick update -----------------------------------------------------
    // `speedKmh` is the instantaneous canonical speed (already computed by
    // sensor/SpeedSensor.cpp or gps/, in km/h regardless of display units).
    // `dtMs` is the elapsed time since the previous call. Call at whatever
    // cadence the sensor task runs (e.g. every 200-1000ms); RideManager
    // integrates distance/time itself so the caller does not need to.
    // Returns true if a new whole km/mi (in the *canonical metric* sense,
    // i.e. km) was just crossed this call, so the caller can trigger the
    // km-crossed chime (docs/DESIGN_SPEC.md dashboard "Behavior").
    bool update(float speedKmh, uint32_t dtMs);

    // --- Snapshot ------------------------------------------------------------
    // Builds a display/BLE-ready snapshot converted into `units`.
    // `unixTimestamp` is stamped as-is into RideSnapshot::timestamp (caller
    // owns wall-clock time, e.g. via NTP-synced RTC or phone-provided time).
    RideSnapshot buildSnapshot(UnitSystem units, uint32_t unixTimestamp) const;

    // Builds a persistable summary of the ride so far (used at stop() time
    // by main.cpp before calling storage::RideHistoryStore::append).
    RideSummary buildSummary(uint32_t startEpoch) const;

private:
    RideState state_ = RideState::Idle;

    float riderWeightKg_;
    float targetDistanceKm_ = 0.0f;

    // Canonical metric accumulators.
    float currentSpeedKmh_ = 0.0f;
    float distanceKm_ = 0.0f;
    float maxSpeedKmh_ = 0.0f;
    uint32_t tripTimeMs_ = 0;
    uint32_t movingTimeMs_ = 0;
    uint32_t segmentElapsedMs_ = 0;
    uint32_t lastKmCrossed_ = 0;

    static float estimateCaloriesKcal(float distanceKm, float avgSpeedKmh,
                                       uint32_t movingTimeSec, float riderWeightKg);
};

}  // namespace rd::ride
