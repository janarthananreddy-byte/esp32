#include "InputDriver.h"

#include <Arduino.h>

#include "../../include/config.h"

namespace rd::display {

void InputDriver::begin() {
    pinMode(pins::BUTTON_MAIN, INPUT_PULLUP);
    if (features::ENCODER_ENABLED) {
        pinMode(pins::ENCODER_A, INPUT_PULLUP);
        pinMode(pins::ENCODER_B, INPUT_PULLUP);
        pinMode(pins::ENCODER_PUSH, INPUT_PULLUP);
        lastEncState_ =
            (digitalRead(pins::ENCODER_A) << 1) | digitalRead(pins::ENCODER_B);
    }
}

void InputDriver::poll(uint32_t nowMs) {
    // Active-low button, debounced.
    const bool rawNow = (digitalRead(pins::BUTTON_MAIN) == LOW);
    if (rawNow != rawPressed_) {
        rawPressed_ = rawNow;
        lastEdgeMs_ = nowMs;
    }
    if (nowMs - lastEdgeMs_ >= kDebounceMs) {
        if (debouncedPressed_ != rawPressed_) {
            debouncedPressed_ = rawPressed_;
            if (debouncedPressed_) {
                pressStartMs_ = nowMs;
                veryLongPressFired_ = false;
                veryLongPressPending_ = true;
            } else {
                veryLongPressPending_ = false;
            }
        }
    }

    if (veryLongPressPending_ && !veryLongPressFired_ &&
        (nowMs - pressStartMs_) >= kPowerToggleHoldMs) {
        veryLongPressFired_ = true;
    }

    if (features::ENCODER_ENABLED) {
        const uint8_t a = digitalRead(pins::ENCODER_A);
        const uint8_t b = digitalRead(pins::ENCODER_B);
        const uint8_t state = (a << 1) | b;
        if (state != lastEncState_) {
            // Standard quadrature transition table: CW vs CCW single-step.
            static const int8_t kTransitionTable[4][4] = {
                {0, -1, 1, 0},
                {1, 0, 0, -1},
                {-1, 0, 0, 1},
                {0, 1, -1, 0},
            };
            encoderAccum_ += kTransitionTable[lastEncState_][state];
            lastEncState_ = state;
        }
    }
}

int16_t InputDriver::consumeEncoderDiff() {
    const int16_t diff = encoderAccum_;
    encoderAccum_ = 0;
    return diff;
}

bool InputDriver::consumeVeryLongPress() {
    if (veryLongPressFired_) {
        veryLongPressFired_ = false;
        veryLongPressPending_ = false;  // don't also fire a power toggle again until next press
        return true;
    }
    return false;
}

}  // namespace rd::display
