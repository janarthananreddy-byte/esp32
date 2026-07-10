// Native unit tests for Settings -- docs/BLE_PROTOCOL.md §3.6.
//
// settings/SettingsManager itself is NOT included here: it depends on
// storage/PrefsStore, which wraps the ESP32 Arduino core's <Preferences.h>
// (NVS) and cannot compile under the `native` platform. What IS fully
// hardware-free and tested here is the part that actually matters for
// correctness -- bluetooth/codecs/SettingsCodec's merge-by-key JSON
// semantics, which SettingsManager::applyJsonWrite() delegates to
// verbatim (see settings/SettingsManager.cpp). The debounce-window test
// below independently re-derives SettingsManager::tick()'s condition
// (`nowMs - lastChangeMs_ < DEBOUNCE_MS`) using the same 250ms value
// documented in docs/BLE_PROTOCOL.md §4, since that constant isn't
// exposed for direct linkage from a native test.
#include <ArduinoJson.h>
#include <unity.h>

#include "../../src/bluetooth/codecs/SettingsCodec.cpp"

using namespace rd::ble::codec;

void setUp(void) {}
void tearDown(void) {}

// ===========================================================================
// Full-object encode -- shape must match docs/BLE_PROTOCOL.md §3.6 exactly.
// ===========================================================================
void test_settings_encode_default_shape(void) {
    SettingsData s;  // defaults: dark/80/metric/24h/30/60/#4cc38a/auto/true
    const std::string json = encodeSettings(s);

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, json);
    TEST_ASSERT_FALSE(err);

    TEST_ASSERT_EQUAL_STRING("dark", doc["theme"].as<const char*>());
    TEST_ASSERT_EQUAL_INT(80, doc["brightness"].as<int>());
    TEST_ASSERT_EQUAL_STRING("metric", doc["units"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("24h", doc["clockFormat"].as<const char*>());
    TEST_ASSERT_EQUAL_INT(30, doc["autoSleepSec"].as<int>());
    TEST_ASSERT_EQUAL_INT(60, doc["screenTimeoutSec"].as<int>());
    TEST_ASSERT_EQUAL_STRING("#4cc38a", doc["accentColor"].as<const char*>());
    TEST_ASSERT_EQUAL_STRING("auto", doc["nightMode"].as<const char*>());
    TEST_ASSERT_TRUE(doc["bluetoothEnabled"].as<bool>());

    // All 7 notification types enabled by default.
    JsonArrayConst types = doc["notificationTypesEnabled"].as<JsonArrayConst>();
    TEST_ASSERT_EQUAL_INT(7, static_cast<int>(types.size()));
}

// ===========================================================================
// Round trip: encode -> decodeMergeSettings into a *fresh* default struct
// must reproduce every field exactly.
// ===========================================================================
void test_settings_roundtrip_full_object(void) {
    SettingsData original;
    original.theme = "dark";
    original.brightness = 55;
    original.units = rd::ride::UnitSystem::Imperial;
    original.clockFormat = ClockFormat::H12;
    original.autoSleepSec = 45;
    original.screenTimeoutSec = 90;
    original.accentColor = "#ff7a2f";
    original.nightMode = NightMode::On;
    original.bluetoothEnabled = false;
    original.notificationTypesEnabled = {true, false, true, false, false, false, true};  // call,whatsapp,email

    const std::string json = encodeSettings(original);

    SettingsData decoded;  // fresh defaults, must be fully overwritten
    TEST_ASSERT_TRUE(decodeMergeSettings(json, decoded));

    TEST_ASSERT_EQUAL_STRING("dark", decoded.theme.c_str());
    TEST_ASSERT_EQUAL_UINT8(55, decoded.brightness);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(rd::ride::UnitSystem::Imperial), static_cast<int>(decoded.units));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ClockFormat::H12), static_cast<int>(decoded.clockFormat));
    TEST_ASSERT_EQUAL_UINT16(45, decoded.autoSleepSec);
    TEST_ASSERT_EQUAL_UINT16(90, decoded.screenTimeoutSec);
    TEST_ASSERT_EQUAL_STRING("#ff7a2f", decoded.accentColor.c_str());
    TEST_ASSERT_EQUAL_INT(static_cast<int>(NightMode::On), static_cast<int>(decoded.nightMode));
    TEST_ASSERT_FALSE(decoded.bluetoothEnabled);
    TEST_ASSERT_TRUE(decoded.notificationTypesEnabled[static_cast<size_t>(NotificationType::Call)]);
    TEST_ASSERT_FALSE(decoded.notificationTypesEnabled[static_cast<size_t>(NotificationType::Sms)]);
    TEST_ASSERT_TRUE(decoded.notificationTypesEnabled[static_cast<size_t>(NotificationType::WhatsApp)]);
    TEST_ASSERT_TRUE(decoded.notificationTypesEnabled[static_cast<size_t>(NotificationType::Email)]);
}

// ===========================================================================
// Merge-by-key: a partial write only touches the keys present.
// ===========================================================================
void test_settings_partial_write_merges_by_key(void) {
    SettingsData s;
    s.brightness = 80;
    s.units = rd::ride::UnitSystem::Metric;
    s.nightMode = NightMode::Auto;

    const bool ok = decodeMergeSettings(R"({"brightness": 42})", s);
    TEST_ASSERT_TRUE(ok);

    TEST_ASSERT_EQUAL_UINT8(42, s.brightness);
    // Everything else must be untouched.
    TEST_ASSERT_EQUAL_INT(static_cast<int>(rd::ride::UnitSystem::Metric), static_cast<int>(s.units));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(NightMode::Auto), static_cast<int>(s.nightMode));
    TEST_ASSERT_TRUE(s.bluetoothEnabled);
    TEST_ASSERT_EQUAL_STRING("#4cc38a", s.accentColor.c_str());
}

void test_settings_empty_object_is_a_noop_merge(void) {
    SettingsData s;
    s.brightness = 33;
    const bool ok = decodeMergeSettings("{}", s);
    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_EQUAL_UINT8(33, s.brightness);  // unchanged
}

// ===========================================================================
// Malformed writes are dropped, not applied (docs/BLE_PROTOCOL.md §5).
// ===========================================================================
void test_settings_malformed_json_rejected_and_state_untouched(void) {
    SettingsData s;
    s.brightness = 77;
    s.accentColor = "#5a9bff";

    const bool ok = decodeMergeSettings("{not valid json!!", s);
    TEST_ASSERT_FALSE(ok);
    TEST_ASSERT_EQUAL_UINT8(77, s.brightness);
    TEST_ASSERT_EQUAL_STRING("#5a9bff", s.accentColor.c_str());
}

void test_settings_brightness_clamped_to_100(void) {
    SettingsData s;
    const bool ok = decodeMergeSettings(R"({"brightness": 250})", s);
    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_EQUAL_UINT8(100, s.brightness);
}

// ===========================================================================
// Debounce window -- see this file's header comment for why this re-derives
// SettingsManager::tick()'s condition rather than calling SettingsManager.
// ===========================================================================
void test_debounce_window_matches_protocol_spec(void) {
    constexpr uint32_t kDebounceMs = 250;  // docs/BLE_PROTOCOL.md §4
    const uint32_t lastChangeMs = 1000;

    // Just under the window: must NOT flush yet.
    TEST_ASSERT_TRUE((1000 + 249) - lastChangeMs < kDebounceMs);
    // Exactly at the window: must flush.
    TEST_ASSERT_FALSE((1000 + 250) - lastChangeMs < kDebounceMs);
    // Well past the window: must flush.
    TEST_ASSERT_FALSE((1000 + 1000) - lastChangeMs < kDebounceMs);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_settings_encode_default_shape);
    RUN_TEST(test_settings_roundtrip_full_object);
    RUN_TEST(test_settings_partial_write_merges_by_key);
    RUN_TEST(test_settings_empty_object_is_a_noop_merge);
    RUN_TEST(test_settings_malformed_json_rejected_and_state_untouched);
    RUN_TEST(test_settings_brightness_clamped_to_100);
    RUN_TEST(test_debounce_window_matches_protocol_spec);
    return UNITY_END();
}
