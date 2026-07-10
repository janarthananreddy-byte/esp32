// RideDial firmware configuration — pins, board constants, feature flags.
//
// Every GPIO used anywhere in the firmware is defined ONCE here as a named
// constant (per docs/WIRING.md and docs/ARCHITECTURE.md's wiring note).
// When porting to a different carrier board, edit only this file.
#pragma once

#include <cstdint>

// ===========================================================================
// Display (QSPI) — Waveshare-class 1.47" round LCD, 412x412, ST77916-class
// ===========================================================================
namespace pins {
constexpr int LCD_SCLK = 40;  // SPI clock
constexpr int LCD_CS   = 42;  // chip select
constexpr int LCD_D0   = 46;  // MOSI / SIO0
constexpr int LCD_D1   = 45;  // SIO1
constexpr int LCD_D2   = 47;  // SIO2
constexpr int LCD_D3   = 48;  // SIO3
constexpr int LCD_RST  = 39;  // active low
constexpr int LCD_TE   = 38;  // tearing-effect, optional
constexpr int LCD_BL   = 41;  // backlight PWM (LEDC)

// ===========================================================================
// Input
// ===========================================================================
constexpr int BUTTON_MAIN     = 0;  // active low, internal pull-up, long-press = power toggle
constexpr int ENCODER_A       = 2;  // optional rotary encoder
constexpr int ENCODER_B       = 3;  // optional rotary encoder
constexpr int ENCODER_PUSH    = 4;  // optional rotary encoder push

// ===========================================================================
// Sensors
// ===========================================================================
constexpr int SPEED_SENSOR       = 5;  // reed/hall, interrupt-driven, falling edge
constexpr int BATTERY_ADC        = 1;  // ADC1_CH0, via 2:1 resistor divider
constexpr int CHARGE_DETECT      = 6;  // optional, active low = charging
constexpr int GPS_UART_TX        = 17; // ESP32 TX -> GPS RX
constexpr int GPS_UART_RX        = 18; // ESP32 RX <- GPS TX
constexpr int BUZZER_PIEZO       = 7;  // optional, PWM tone, km-crossed chime
}  // namespace pins

// ===========================================================================
// Display geometry (docs/DESIGN_SPEC.md)
// ===========================================================================
namespace display {
constexpr int WIDTH  = 412;
constexpr int HEIGHT = 412;
constexpr int CENTER_X = 206;
constexpr int CENTER_Y = 206;
constexpr uint32_t LEDC_BACKLIGHT_CHANNEL = 0;
constexpr uint32_t LEDC_BACKLIGHT_FREQ_HZ = 5000;
constexpr uint8_t  LEDC_BACKLIGHT_RES_BITS = 10;  // 0..1023 duty
}  // namespace display

// ===========================================================================
// Feature flags
// ===========================================================================
namespace features {
// GPS module present (optional hardware). When false, ride/ falls back to
// wheel-sensor-derived speed/distance only (see gps/SpeedSource.h).
constexpr bool GPS_ENABLED = false;

// Rotary encoder present in addition to (or instead of) the single button.
constexpr bool ENCODER_ENABLED = false;

// Piezo buzzer present for the km-crossed chime (docs/DESIGN_SPEC.md #3).
constexpr bool BUZZER_ENABLED = false;

// Charger STAT pin wired for hardware charge detection; when false,
// battery/BatteryMonitor.cpp infers charge state from voltage trend only.
constexpr bool CHARGE_DETECT_ENABLED = false;

// Compile OTA characteristic handling. Kept behind a flag so a minimal
// build (e.g. bench bring-up) can drop esp_ota_* + SHA-256 codepaths.
constexpr bool OTA_ENABLED = true;
}  // namespace features

// ===========================================================================
// Firmware identity (docs/BLE_PROTOCOL.md §3.1 Device Info)
// ===========================================================================
namespace fw {
constexpr const char* MODEL        = "RideDial ESP32-S3";
constexpr const char* VERSION      = "1.2.0";
constexpr const char* HARDWARE_REV = "rev-B";
constexpr int PROTOCOL_VERSION     = 1;
}  // namespace fw

// ===========================================================================
// Wheel / sensor calibration defaults (overridable via Settings/NVS later
// if exposed; §3.6 does not currently include wheelCircumferenceMm, so this
// is a firmware-local constant per docs/FUTURE_EXTENSIONS.md's "additive
// field" guidance should it ever need to become user-configurable).
// ===========================================================================
namespace sensor_cfg {
constexpr float WHEEL_CIRCUMFERENCE_MM = 2105.0f;  // 700x25c reference
constexpr uint32_t SPEED_TIMEOUT_MS    = 3000;     // no pulses -> speed = 0
constexpr uint32_t DEBOUNCE_US         = 8000;     // ignore edges closer than this
}  // namespace sensor_cfg
