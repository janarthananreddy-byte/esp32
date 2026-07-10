#include "NmeaParser.h"

#include <cstdlib>
#include <vector>

namespace rd::gps {

namespace {

constexpr float KNOTS_TO_KMH = 1.852f;

std::vector<std::string> split(const std::string& s, char delim) {
    std::vector<std::string> out;
    size_t start = 0;
    while (true) {
        size_t pos = s.find(delim, start);
        if (pos == std::string::npos) {
            out.push_back(s.substr(start));
            break;
        }
        out.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
    return out;
}

// Converts NMEA "ddmm.mmmm" (or "dddmm.mmmm" for longitude) into decimal
// degrees. `hemisphere` is 'N'/'S'/'E'/'W'.
float toDecimalDegrees(const std::string& raw, char hemisphere) {
    if (raw.empty()) return 0.0f;
    const double value = std::atof(raw.c_str());
    const int degrees = static_cast<int>(value / 100.0);
    const double minutes = value - (degrees * 100.0);
    double decimal = degrees + minutes / 60.0;
    if (hemisphere == 'S' || hemisphere == 'W') decimal = -decimal;
    return static_cast<float>(decimal);
}

bool checksumValid(const std::string& line) {
    const size_t dollar = line.find('$');
    const size_t star = line.find('*');
    if (dollar == std::string::npos) return false;
    if (star == std::string::npos) return true;  // no checksum present -- accept

    uint8_t computed = 0;
    for (size_t i = dollar + 1; i < star; i++) {
        computed ^= static_cast<uint8_t>(line[i]);
    }

    if (star + 2 >= line.size()) return false;
    const std::string hex = line.substr(star + 1, 2);
    const uint8_t expected = static_cast<uint8_t>(std::strtol(hex.c_str(), nullptr, 16));
    return computed == expected;
}

}  // namespace

bool parseNmeaSentence(const std::string& lineIn, GpsFix& out) {
    if (lineIn.size() < 6) return false;
    if (!checksumValid(lineIn)) return false;

    // Strip checksum suffix (and any trailing CR/LF) before field-splitting.
    std::string line = lineIn;
    const size_t star = line.find('*');
    if (star != std::string::npos) line = line.substr(0, star);

    std::vector<std::string> fields = split(line, ',');
    if (fields.empty()) return false;

    const std::string& sentenceId = fields[0];  // e.g. "$GPRMC" / "$GNRMC"
    if (sentenceId.size() < 6) return false;
    const std::string type = sentenceId.substr(3);  // "RMC", "GGA", ...
    if (type != "RMC") return false;                 // only RMC carries speed-over-ground

    if (fields.size() < 8) return false;

    GpsFix fix;
    fix.valid = (!fields[2].empty() && fields[2][0] == 'A');

    if (fix.valid) {
        fix.latitude = toDecimalDegrees(fields[3], fields[4].empty() ? 'N' : fields[4][0]);
        fix.longitude = toDecimalDegrees(fields[5], fields[6].empty() ? 'E' : fields[6][0]);
        fix.speedKmh = fields[7].empty() ? 0.0f : static_cast<float>(std::atof(fields[7].c_str())) * KNOTS_TO_KMH;
    }

    out = fix;
    return true;
}

}  // namespace rd::gps
