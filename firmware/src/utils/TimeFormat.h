// Time/format helpers used by ride metrics and UI labels. Pure functions,
// no hardware dependency -> safe to use from native unit tests.
#pragma once

#include <cstdint>
#include <cstdio>

namespace rd::fmt {

// Formats seconds as "mm:ss" (matches DESIGN_SPEC.md SEGMENT stat & clock
// helpers). Clamps negative input to 0. Caller-provided buffer must be >= 6
// bytes ("mm:ss\0"); for durations >= 100 minutes the minutes field simply
// grows (buffer should be sized accordingly by the caller if that matters).
inline void secondsToMMSS(int32_t totalSeconds, char* out, size_t outLen) {
    if (totalSeconds < 0) totalSeconds = 0;
    int32_t mm = totalSeconds / 60;
    int32_t ss = totalSeconds % 60;
    std::snprintf(out, outLen, "%02ld:%02ld", static_cast<long>(mm), static_cast<long>(ss));
}

// Formats a 24h HH:MM clock string.
inline void hhmm(int hour24, int minute, char* out, size_t outLen) {
    std::snprintf(out, outLen, "%02d:%02d", hour24, minute);
}

}  // namespace rd::fmt
