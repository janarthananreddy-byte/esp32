// LittleFS-backed append-only ride history log. One JSON object per line
// (JSONL) at /ride_history.jsonl — cheap to append (no rewrite of prior
// entries) and cheap to stream back to a phone app for ride-history sync.
//
// Device-only (depends on <LittleFS.h>); not compiled under `native`.
#pragma once

#include <functional>

#include "../ride/RideTypes.h"

namespace rd::storage {

class RideHistoryStore {
public:
    // Mounts LittleFS (formatting on first boot if needed, matching
    // board_build.filesystem = littlefs in platformio.ini). Call once from
    // setup().
    bool begin();

    // Appends one completed ride as a JSON line:
    // {"date":1735500000,"distanceKm":15.3,"avgSpeedKmh":19.8,"maxSpeedKmh":31.2,"durationSec":4521,"calories":412}
    bool append(const rd::ride::RideSummary& summary);

    // Streams every stored ride to `cb` in file order (oldest first).
    // Returns the number of entries visited.
    size_t forEach(const std::function<void(const rd::ride::RideSummary&)>& cb);

    // Total on-disk size of the history log, for storage-pressure checks.
    size_t sizeBytes() const;

    // Deletes the entire log (used only for factory reset / test rigs).
    void clear();

private:
    static constexpr const char* PATH = "/ride_history.jsonl";
    bool began_ = false;
};

}  // namespace rd::storage
