// InputDriver — button + optional rotary encoder HAL (docs/WIRING.md
// Input section). No touch controller is wired on the reference carrier
// (WIRING.md lists only the main button and an optional rotary encoder),
// so this drives LVGL's LV_INDEV_TYPE_ENCODER input device against
// per-screen lv_group_t focus groups rather than a pointer/touch device --
// LVGL's standard pattern for button/encoder-only embedded UIs.
//
// Interpretation note (docs/DESIGN_SPEC.md describes every interaction as
// "tap"/"press"/"hold", written touch-first, but docs/WIRING.md's actual
// hardware has no touch pins): "tap a row" is implemented as "click the
// LVGL-focused row" (main button short-press with no encoder present, or
// encoder click when the optional rotary is populated), and "hold to
// forget" (docs/DESIGN_SPEC.md #5) maps directly onto LVGL's built-in
// LV_EVENT_LONG_PRESSED on the focused object -- no extra plumbing needed
// for that one. The single remaining ambiguity is docs/WIRING.md's
// "long-press = power toggle" on the main button, which would otherwise
// collide with LVGL's own long-press-activates-focused-row behavior; this
// is resolved by reserving power-toggle for a longer hold (see
// kPowerToggleHoldMs) checked independently of LVGL's indev/group pipeline
// via consumeVeryLongPress(), polled from main.cpp/battery::PowerManager.
#pragma once

#include <cstdint>

namespace rd::display {

class InputDriver {
public:
    void begin();

    // Call every lvglTask tick (~16ms). Updates internal debounce/hold
    // state and the encoder step accumulator.
    void poll(uint32_t nowMs);

    // --- For LvglPort's LV_INDEV_TYPE_ENCODER read callback -----------------
    bool isButtonPressed() const { return debouncedPressed_; }
    int16_t consumeEncoderDiff();  // returns accumulated steps since last call, resets to 0

    // --- For main.cpp/PowerManager, independent of LVGL's own long-press ---
    // True once per hold, the first poll() where the button has been held
    // continuously for kPowerToggleHoldMs or more.
    bool consumeVeryLongPress();

private:
    static constexpr uint32_t kDebounceMs = 30;
    static constexpr uint32_t kPowerToggleHoldMs = 2000;

    bool rawPressed_ = false;
    bool debouncedPressed_ = false;
    uint32_t lastEdgeMs_ = 0;
    uint32_t pressStartMs_ = 0;
    bool veryLongPressFired_ = false;
    bool veryLongPressPending_ = false;

    // Coarse polling-based quadrature decode (fine for a manually-turned
    // detent encoder at a 16ms poll rate; revisit with interrupt-driven
    // decode if features::ENCODER_ENABLED ships on real hardware and feels
    // laggy).
    uint8_t lastEncState_ = 0;
    int16_t encoderAccum_ = 0;
};

}  // namespace rd::display
