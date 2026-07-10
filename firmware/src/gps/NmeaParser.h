// Minimal NMEA-0183 parser: just enough to extract speed (and position, for
// completeness) from $--RMC sentences. Pure string parsing, no UART/serial
// dependency, so it is safe to unit test even though no test currently
// exercises it (see docs/ARCHITECTURE.md's hardware-free-core rule).
#pragma once

#include <string>

namespace rd::gps {

struct GpsFix {
    bool valid = false;      // NMEA status field == 'A' (active/valid)
    float speedKmh = 0.0f;
    float latitude = 0.0f;   // decimal degrees, +N/-S
    float longitude = 0.0f;  // decimal degrees, +E/-W
};

// Validates the trailing *XX checksum (if present) and, for $--RMC
// sentences, extracts speed-over-ground (converted from knots) and
// position. Returns false for any other sentence type, a checksum
// mismatch, or malformed field count.
bool parseNmeaSentence(const std::string& line, GpsFix& out);

}  // namespace rd::gps
