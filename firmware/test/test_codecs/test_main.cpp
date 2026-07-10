// Native unit tests for bluetooth/codecs/ -- JSON (de)serialization for the
// characteristics in docs/BLE_PROTOCOL.md, exercised independent of NimBLE
// (see docs/ARCHITECTURE.md: "a clean per-characteristic codec layer ...
// so parsing/serialization is unit-testable independent of NimBLE").
// Covers Battery (§3.2) and Ride Data (§3.3) per the task brief, plus
// Music (§3.4), Weather (§3.7) and Navigation (§3.5) for broader coverage.
// Settings (§3.6) has its own dedicated suite in test/test_settings/.
#include <ArduinoJson.h>
#include <unity.h>

#include "../../src/bluetooth/codecs/BatteryCodec.cpp"
#include "../../src/bluetooth/codecs/MusicCodec.cpp"
#include "../../src/bluetooth/codecs/NavigationCodec.cpp"
#include "../../src/bluetooth/codecs/RideDataCodec.cpp"
#include "../../src/bluetooth/codecs/WeatherCodec.cpp"

using namespace rd::ble::codec;

void setUp(void) {}
void tearDown(void) {}

// ===========================================================================
// Battery -- docs/BLE_PROTOCOL.md §3.2
// {"level":82,"charging":false,"voltageMv":3980,"lowBattery":false}
// ===========================================================================
void test_battery_encode_exact_field_shape(void) {
    BatteryStatus status;
    status.level = 82;
    status.charging = false;
    status.voltageMv = 3980;
    status.lowBattery = false;

    const std::string json = encodeBattery(status);

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, json);
    TEST_ASSERT_FALSE(err);
    TEST_ASSERT_EQUAL_INT(82, doc["level"].as<int>());
    TEST_ASSERT_FALSE(doc["charging"].as<bool>());
    TEST_ASSERT_EQUAL_INT(3980, doc["voltageMv"].as<int>());
    TEST_ASSERT_FALSE(doc["lowBattery"].as<bool>());
    // Exactly these 4 keys, no more, no less.
    TEST_ASSERT_EQUAL_INT(4, static_cast<int>(doc.as<JsonObjectConst>().size()));
}

void test_battery_low_flag_roundtrips(void) {
    BatteryStatus status;
    status.level = 5;
    status.charging = false;
    status.voltageMv = 3450;
    status.lowBattery = true;

    JsonDocument doc;
    deserializeJson(doc, encodeBattery(status));
    TEST_ASSERT_TRUE(doc["lowBattery"].as<bool>());
    TEST_ASSERT_EQUAL_INT(5, doc["level"].as<int>());
}

// ===========================================================================
// Ride Data -- docs/BLE_PROTOCOL.md §3.3 (full field set)
// ===========================================================================
void test_ride_data_encode_full_field_set(void) {
    rd::ride::RideSnapshot snap;
    snap.state = rd::ride::RideState::Riding;
    snap.units = rd::ride::UnitSystem::Metric;
    snap.speed = 22.4f;
    snap.avgSpeed = 19.8f;
    snap.maxSpeed = 31.2f;
    snap.distance = 15.3f;
    snap.distanceRemaining = 2.4f;
    snap.tripTimeSec = 4521;
    snap.movingTimeSec = 4110;
    snap.segmentElapsedSec = 92;
    snap.calories = 412;
    snap.zone = rd::ride::SpeedZone::Steady;
    snap.lastKmCrossed = 15;
    snap.timestamp = 1735500000;
    // cadence/heartRate/elevationM left unset -> must serialize as null.

    RideDataExtras extras;
    extras.battery = 82;
    extras.temperature = 29;
    extras.weather = "sunny";
    extras.music = "Believer";
    extras.artist = "Imagine Dragons";

    const std::string json = encodeRideData(snap, extras);

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, json);
    TEST_ASSERT_FALSE(err);

    TEST_ASSERT_EQUAL_STRING("riding", doc["state"].as<const char*>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 22.4f, doc["speed"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 19.8f, doc["avgSpeed"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 31.2f, doc["maxSpeed"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.3f, doc["distance"].as<float>());
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 2.4f, doc["distanceRemaining"].as<float>());
    TEST_ASSERT_EQUAL_UINT32(4521, doc["tripTimeSec"].as<uint32_t>());
    TEST_ASSERT_EQUAL_UINT32(4110, doc["movingTimeSec"].as<uint32_t>());
    TEST_ASSERT_EQUAL_UINT32(92, doc["segmentElapsedSec"].as<uint32_t>());
    TEST_ASSERT_EQUAL_UINT32(412, doc["calories"].as<uint32_t>());

    // Reserved fields (docs/FUTURE_EXTENSIONS.md): must be present AND null,
    // not simply absent -- apps key off explicit null per §5.
    TEST_ASSERT_TRUE(doc["cadence"].isNull());
    TEST_ASSERT_TRUE(doc["heartRate"].isNull());
    TEST_ASSERT_TRUE(doc["elevationM"].isNull());

    TEST_ASSERT_EQUAL_INT(82, doc["battery"].as<int>());
    TEST_ASSERT_EQUAL_INT(29, doc["temperature"].as<int>());
    TEST_ASSERT_EQUAL_STRING("sunny", doc["weather"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("Believer", doc["music"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("Imagine Dragons", doc["artist"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("metric", doc["units"].as<const char*>());
    TEST_ASSERT_EQUAL_UINT32(15, doc["lastKmCrossed"].as<uint32_t>());
    TEST_ASSERT_EQUAL_UINT32(1735500000, doc["timestamp"].as<uint32_t>());

    // `zone` must NOT be transmitted -- it's derived client-side from
    // `speed` using the shared thresholds, not part of the §3.3 schema.
    TEST_ASSERT_TRUE(doc["zone"].isNull());
}

void test_ride_data_idle_state_string(void) {
    rd::ride::RideSnapshot snap;  // default-constructed = Idle
    RideDataExtras extras;
    JsonDocument doc;
    deserializeJson(doc, encodeRideData(snap, extras));
    TEST_ASSERT_EQUAL_STRING("idle", doc["state"].as<const char*>());
}

// ===========================================================================
// Music Control -- docs/BLE_PROTOCOL.md §3.4
// ===========================================================================
void test_music_now_playing_roundtrip(void) {
    NowPlaying np;
    np.track = "Believer";
    np.artist = "Imagine Dragons";
    np.album = "Evolve";
    np.isPlaying = true;
    np.volume = 70;
    np.source = "spotify";

    const std::string json = encodeNowPlaying(np);

    NowPlaying decoded;
    TEST_ASSERT_TRUE(decodeNowPlaying(json, decoded));
    TEST_ASSERT_EQUAL_STRING("Believer", decoded.track.c_str());
    TEST_ASSERT_EQUAL_STRING("Imagine Dragons", decoded.artist.c_str());
    TEST_ASSERT_EQUAL_STRING("Evolve", decoded.album.c_str());
    TEST_ASSERT_TRUE(decoded.isPlaying);
    TEST_ASSERT_EQUAL_UINT8(70, decoded.volume);
    TEST_ASSERT_EQUAL_STRING("spotify", decoded.source.c_str());
}

void test_music_decode_rejects_wrong_type(void) {
    NowPlaying decoded;
    const bool ok = decodeNowPlaying(R"({"type":"command","action":"play"})", decoded);
    TEST_ASSERT_FALSE(ok);
}

void test_music_command_volume_includes_value(void) {
    const std::string json = encodeMusicCommand(MusicCommandAction::Volume, 60);
    JsonDocument doc;
    deserializeJson(doc, json);
    TEST_ASSERT_EQUAL_STRING("command", doc["type"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("volume", doc["action"].as<const char*>());
    TEST_ASSERT_EQUAL_INT(60, doc["value"].as<int>());
}

void test_music_command_play_omits_value(void) {
    const std::string json = encodeMusicCommand(MusicCommandAction::Play);
    JsonDocument doc;
    deserializeJson(doc, json);
    TEST_ASSERT_EQUAL_STRING("play", doc["action"].as<const char*>());
    TEST_ASSERT_TRUE(doc["value"].isNull());
}

// ===========================================================================
// Weather -- docs/BLE_PROTOCOL.md §3.7
// ===========================================================================
void test_weather_decode_valid(void) {
    WeatherData w;
    const bool ok =
        decodeWeather(R"({"temperature":18,"condition":"sunny","icon":"sun","humidity":55,"windKph":12})", w);
    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_EQUAL_INT16(18, w.temperature);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(WeatherCondition::Sunny), static_cast<int>(w.condition));
    TEST_ASSERT_EQUAL_STRING("sun", w.icon.c_str());
    TEST_ASSERT_EQUAL_UINT8(55, w.humidity);
    TEST_ASSERT_EQUAL_UINT16(12, w.windKph);
}

void test_weather_decode_rejects_missing_condition(void) {
    WeatherData w;
    const bool ok = decodeWeather(R"({"temperature":18})", w);
    TEST_ASSERT_FALSE(ok);
}

void test_weather_decode_rejects_malformed_json(void) {
    WeatherData w;
    const bool ok = decodeWeather("{not valid json", w);
    TEST_ASSERT_FALSE(ok);
}

// ===========================================================================
// Navigation -- docs/BLE_PROTOCOL.md §3.5
// ===========================================================================
void test_navigation_decode_full_payload(void) {
    NavState nav;
    const bool ok = decodeNavigation(
        R"({"active":true,"nextTurn":"left","distanceM":240,"street":"Baker Street","eta":"18:42","etaMinutes":12})",
        nav);
    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_TRUE(nav.active);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(NavTurn::Left), static_cast<int>(nav.nextTurn));
    TEST_ASSERT_EQUAL_UINT32(240, nav.distanceM);
    TEST_ASSERT_EQUAL_STRING("Baker Street", nav.street.c_str());
    TEST_ASSERT_EQUAL_STRING("18:42", nav.eta.c_str());
    TEST_ASSERT_EQUAL_UINT32(12, nav.etaMinutes);
}

void test_navigation_decode_clear_overlay(void) {
    NavState nav;
    nav.active = true;
    nav.street = "stale data";
    const bool ok = decodeNavigation(R"({"active": false})", nav);
    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_FALSE(nav.active);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_battery_encode_exact_field_shape);
    RUN_TEST(test_battery_low_flag_roundtrips);
    RUN_TEST(test_ride_data_encode_full_field_set);
    RUN_TEST(test_ride_data_idle_state_string);
    RUN_TEST(test_music_now_playing_roundtrip);
    RUN_TEST(test_music_decode_rejects_wrong_type);
    RUN_TEST(test_music_command_volume_includes_value);
    RUN_TEST(test_music_command_play_omits_value);
    RUN_TEST(test_weather_decode_valid);
    RUN_TEST(test_weather_decode_rejects_missing_condition);
    RUN_TEST(test_weather_decode_rejects_malformed_json);
    RUN_TEST(test_navigation_decode_full_payload);
    RUN_TEST(test_navigation_decode_clear_overlay);
    return UNITY_END();
}
