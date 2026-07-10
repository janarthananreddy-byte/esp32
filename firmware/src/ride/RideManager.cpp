#include "RideManager.h"

#include <algorithm>
#include <cmath>

namespace rd::ride {

void RideManager::start() {
    state_ = RideState::Riding;
    currentSpeedKmh_ = 0.0f;
    distanceKm_ = 0.0f;
    maxSpeedKmh_ = 0.0f;
    tripTimeMs_ = 0;
    movingTimeMs_ = 0;
    segmentElapsedMs_ = 0;
    lastKmCrossed_ = 0;
}

void RideManager::pause() {
    if (state_ == RideState::Riding) {
        state_ = RideState::Paused;
        currentSpeedKmh_ = 0.0f;
    }
}

void RideManager::resume() {
    if (state_ == RideState::Paused) {
        state_ = RideState::Riding;
    }
}

void RideManager::stop() {
    state_ = RideState::Idle;
    currentSpeedKmh_ = 0.0f;
}

bool RideManager::update(float speedKmh, uint32_t dtMs) {
    if (state_ == RideState::Idle) {
        currentSpeedKmh_ = 0.0f;
        return false;
    }

    currentSpeedKmh_ = std::max(0.0f, speedKmh);
    tripTimeMs_ += dtMs;

    bool kmCrossed = false;
    if (state_ == RideState::Riding) {
        segmentElapsedMs_ += dtMs;

        if (currentSpeedKmh_ > 0.0f) {
            movingTimeMs_ += dtMs;

            const float deltaKm = currentSpeedKmh_ * (static_cast<float>(dtMs) / 3600000.0f);
            distanceKm_ += deltaKm;

            if (currentSpeedKmh_ > maxSpeedKmh_) {
                maxSpeedKmh_ = currentSpeedKmh_;
            }

            const uint32_t wholeKm = static_cast<uint32_t>(distanceKm_);
            if (wholeKm > lastKmCrossed_) {
                lastKmCrossed_ = wholeKm;
                segmentElapsedMs_ = 0;
                kmCrossed = true;
            }
        }
    }

    return kmCrossed;
}

float RideManager::estimateCaloriesKcal(float distanceKm, float avgSpeedKmh,
                                         uint32_t movingTimeSec, float riderWeightKg) {
    (void)distanceKm;
    if (movingTimeSec == 0) return 0.0f;

    // Approximate cycling MET (Metabolic Equivalent of Task) by average
    // moving speed band. Coarse but monotonic and good enough for an
    // on-dashboard estimate; not a medical/fitness-grade calculation.
    float met;
    if (avgSpeedKmh < 16.0f) {
        met = 4.0f;
    } else if (avgSpeedKmh < 19.0f) {
        met = 6.0f;
    } else if (avgSpeedKmh < 22.4f) {
        met = 8.0f;
    } else if (avgSpeedKmh < 25.6f) {
        met = 10.0f;
    } else if (avgSpeedKmh < 30.6f) {
        met = 12.0f;
    } else {
        met = 15.8f;
    }

    const float hours = static_cast<float>(movingTimeSec) / 3600.0f;
    return met * riderWeightKg * hours;
}

RideSnapshot RideManager::buildSnapshot(UnitSystem units, uint32_t unixTimestamp) const {
    RideSnapshot snap;
    snap.state = state_;
    snap.units = units;
    snap.timestamp = unixTimestamp;

    const uint32_t movingTimeSec = movingTimeMs_ / 1000;
    const float avgSpeedKmh =
        movingTimeSec > 0 ? distanceKm_ / (static_cast<float>(movingTimeSec) / 3600.0f) : 0.0f;

    const float distanceRemainingKm =
        targetDistanceKm_ > 0.0f ? std::max(0.0f, targetDistanceKm_ - distanceKm_) : 0.0f;

    const bool imperial = (units == UnitSystem::Imperial);
    const float speedConv = imperial ? KM_TO_MI : 1.0f;   // km/h -> mph uses same factor as km -> mi
    const float distConv = imperial ? KM_TO_MI : 1.0f;

    snap.speed = currentSpeedKmh_ * speedConv;
    snap.avgSpeed = avgSpeedKmh * speedConv;
    snap.maxSpeed = maxSpeedKmh_ * speedConv;
    snap.distance = distanceKm_ * distConv;
    snap.distanceRemaining = distanceRemainingKm * distConv;

    snap.tripTimeSec = tripTimeMs_ / 1000;
    snap.movingTimeSec = movingTimeSec;
    snap.segmentElapsedSec = segmentElapsedMs_ / 1000;
    snap.calories = static_cast<uint32_t>(std::lround(
        estimateCaloriesKcal(distanceKm_, avgSpeedKmh, movingTimeSec, riderWeightKg_)));

    // Reserved fields — left unset (serializes to JSON null) until a real
    // sensor exists, per docs/FUTURE_EXTENSIONS.md.
    snap.cadence.reset();
    snap.heartRate.reset();
    snap.elevationM.reset();

    // Zone classification always uses canonical km/h, never the converted
    // display-unit speed (see RideTypes.h comment).
    snap.zone = classifySpeedZone(currentSpeedKmh_);
    snap.lastKmCrossed = lastKmCrossed_;

    return snap;
}

RideSummary RideManager::buildSummary(uint32_t startEpoch) const {
    RideSummary sum;
    sum.startEpoch = startEpoch;
    sum.distanceKm = distanceKm_;
    const uint32_t movingTimeSec = movingTimeMs_ / 1000;
    sum.avgSpeedKmh =
        movingTimeSec > 0 ? distanceKm_ / (static_cast<float>(movingTimeSec) / 3600.0f) : 0.0f;
    sum.maxSpeedKmh = maxSpeedKmh_;
    sum.durationSec = tripTimeMs_ / 1000;
    sum.calories = static_cast<uint32_t>(
        std::lround(estimateCaloriesKcal(distanceKm_, sum.avgSpeedKmh, movingTimeSec, riderWeightKg_)));
    return sum;
}

}  // namespace rd::ride
