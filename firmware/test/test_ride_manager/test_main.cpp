// Native unit tests for ride/RideManager -- pure-logic ride state machine
// and metrics computation, no hardware. Run with `pio test -e native`.
//
// Includes RideManager.cpp directly rather than linking against a
// PlatformIO lib target (see platformio.ini's [env:native] comment for
// why): RideManager.{h,cpp} have zero Arduino/ESP-IDF dependencies, so
// this is a plain host-compiled translation unit.
#include <unity.h>

#include "../../src/ride/RideManager.cpp"

using namespace rd::ride;

void setUp(void) {}
void tearDown(void) {}

// --- Speed zone classification (docs/DESIGN_SPEC.md thresholds) ------------
// EASY <= 18 km/h, STEADY 18.1-25 km/h, FAST > 25 km/h. Boundaries matter:
// exactly 18.0 and exactly 25.0 are inclusive on the lower zone per the
// spec's "<=" wording.
void test_zone_classification_boundaries(void) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SpeedZone::Easy), static_cast<int>(classifySpeedZone(0.0f)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SpeedZone::Easy), static_cast<int>(classifySpeedZone(18.0f)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SpeedZone::Steady), static_cast<int>(classifySpeedZone(18.1f)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SpeedZone::Steady), static_cast<int>(classifySpeedZone(25.0f)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SpeedZone::Fast), static_cast<int>(classifySpeedZone(25.1f)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(SpeedZone::Fast), static_cast<int>(classifySpeedZone(100.0f)));
}

// --- Idle state: update() must not accumulate anything ----------------------
void test_idle_state_does_not_accumulate(void) {
    RideManager rm;
    const bool crossed = rm.update(50.0f, 1000);
    TEST_ASSERT_FALSE(crossed);

    const RideSnapshot snap = rm.buildSnapshot(UnitSystem::Metric, 0);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RideState::Idle), static_cast<int>(snap.state));
    TEST_ASSERT_EQUAL_UINT32(0, snap.tripTimeSec);
    TEST_ASSERT_EQUAL_UINT32(0, snap.movingTimeSec);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, snap.distance);
}

// --- Basic distance/speed integration at a constant speed --------------------
// 36 km/h for exactly 1 simulated hour (a single big update() call is valid
// -- the integration math has no per-tick assumptions) should yield exactly
// 36 km distance, 36 km/h avg speed, and 36 km/h max speed.
void test_constant_speed_one_hour_integration(void) {
    RideManager rm;
    rm.start();
    rm.update(36.0f, 3600000);  // 1 hour, in ms

    const RideSnapshot snap = rm.buildSnapshot(UnitSystem::Metric, 1234);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 36.0f, snap.speed);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 36.0f, snap.distance);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 36.0f, snap.avgSpeed);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 36.0f, snap.maxSpeed);
    TEST_ASSERT_EQUAL_UINT32(3600, snap.tripTimeSec);
    TEST_ASSERT_EQUAL_UINT32(3600, snap.movingTimeSec);
    TEST_ASSERT_EQUAL_UINT32(1234, snap.timestamp);
}

// --- Unit conversion: buildSnapshot(Imperial) applies km->mi consistently ---
void test_imperial_unit_conversion(void) {
    RideManager rm;
    rm.start();
    rm.update(36.0f, 3600000);  // 36 km in 1 hour, as above

    const RideSnapshot snap = rm.buildSnapshot(UnitSystem::Imperial, 0);
    const float expectedMph = 36.0f * KM_TO_MI;  // ~22.37
    TEST_ASSERT_FLOAT_WITHIN(0.05f, expectedMph, snap.speed);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, expectedMph, snap.distance);
    TEST_ASSERT_EQUAL_STRING("imperial", unitSystemToString(snap.units));
}

// --- Pause: trip time keeps advancing, distance/moving time do not ----------
void test_pause_freezes_distance_but_not_trip_time(void) {
    RideManager rm;
    rm.start();
    rm.update(36.0f, 1000);  // 1s riding @ 36km/h -> 0.01 km
    rm.pause();
    rm.update(36.0f, 1000);  // 1s paused -- must not add distance

    const RideSnapshot snap = rm.buildSnapshot(UnitSystem::Metric, 0);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RideState::Paused), static_cast<int>(snap.state));
    TEST_ASSERT_FLOAT_WITHIN(0.0005f, 0.01f, snap.distance);
    TEST_ASSERT_EQUAL_UINT32(2, snap.tripTimeSec);   // both seconds count toward trip time
    TEST_ASSERT_EQUAL_UINT32(1, snap.movingTimeSec);  // only the riding second counts as moving

    rm.resume();
    rm.update(36.0f, 1000);  // 1s riding again -> another 0.01 km
    const RideSnapshot snap2 = rm.buildSnapshot(UnitSystem::Metric, 0);
    TEST_ASSERT_FLOAT_WITHIN(0.0005f, 0.02f, snap2.distance);
    TEST_ASSERT_EQUAL_UINT32(3, snap2.tripTimeSec);
    TEST_ASSERT_EQUAL_UINT32(2, snap2.movingTimeSec);
}

// --- Km-crossed detection + SEGMENT timer reset ------------------------------
// 101 one-second ticks at 36 km/h (0.01 km/tick) cross the 1 km mark exactly
// once; segmentElapsedSec must have been reset at that crossing, so it can
// be at most 1 tick's worth by the time the loop ends.
void test_km_crossed_fires_once_and_resets_segment_timer(void) {
    RideManager rm;
    rm.start();

    int crossedCount = 0;
    for (int i = 0; i < 101; i++) {
        if (rm.update(36.0f, 1000)) crossedCount++;
    }

    TEST_ASSERT_EQUAL_INT(1, crossedCount);
    const RideSnapshot snap = rm.buildSnapshot(UnitSystem::Metric, 0);
    TEST_ASSERT_EQUAL_UINT32(1, snap.lastKmCrossed);
    TEST_ASSERT_TRUE(snap.segmentElapsedSec <= 1);
}

// --- Reserved fields (cadence/heartRate/elevationM) stay unset ---------------
// docs/FUTURE_EXTENSIONS.md: these serialize as JSON null until a real
// sensor exists. At the RideManager level that means std::optional::
// has_value() must be false.
void test_reserved_fields_unset(void) {
    RideManager rm;
    rm.start();
    rm.update(20.0f, 5000);
    const RideSnapshot snap = rm.buildSnapshot(UnitSystem::Metric, 0);
    TEST_ASSERT_FALSE(snap.cadence.has_value());
    TEST_ASSERT_FALSE(snap.heartRate.has_value());
    TEST_ASSERT_FALSE(snap.elevationM.has_value());
}

// --- Calories are zero until there's moving time -----------------------------
void test_calories_zero_with_no_moving_time(void) {
    RideManager rm;
    rm.start();
    const RideSnapshot snap = rm.buildSnapshot(UnitSystem::Metric, 0);
    TEST_ASSERT_EQUAL_UINT32(0, snap.calories);
}

// --- stop()/start() resets accumulators for the next ride --------------------
void test_start_resets_previous_ride_accumulators(void) {
    RideManager rm;
    rm.start();
    rm.update(30.0f, 60000);  // 1 minute @ 30km/h -> 0.5 km
    rm.stop();

    rm.start();  // new ride
    const RideSnapshot snap = rm.buildSnapshot(UnitSystem::Metric, 0);
    TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, snap.distance);
    TEST_ASSERT_EQUAL_UINT32(0, snap.tripTimeSec);
    TEST_ASSERT_EQUAL_UINT32(0, snap.lastKmCrossed);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_zone_classification_boundaries);
    RUN_TEST(test_idle_state_does_not_accumulate);
    RUN_TEST(test_constant_speed_one_hour_integration);
    RUN_TEST(test_imperial_unit_conversion);
    RUN_TEST(test_pause_freezes_distance_but_not_trip_time);
    RUN_TEST(test_km_crossed_fires_once_and_resets_segment_timer);
    RUN_TEST(test_reserved_fields_unset);
    RUN_TEST(test_calories_zero_with_no_moving_time);
    RUN_TEST(test_start_resets_previous_ride_accumulators);
    return UNITY_END();
}
