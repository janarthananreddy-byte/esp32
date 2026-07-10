// Ride Data codec — docs/BLE_PROTOCOL.md §3.3. Notify only, Device->Phone,
// 1Hz while riding (see BLE_PROTOCOL.md §4 timing guidance; the 1Hz timer
// lives in bluetooth/GattServer, not here).
//
// The wire payload is a superset merging ride/RideManager's RideSnapshot
// with the latest battery/temperature/weather/music state owned by other
// modules -- RideManager itself has no knowledge of battery or weather.
#pragma once

#include <cstdint>
#include <string>

#include "../../ride/RideTypes.h"

namespace rd::ble::codec {

// Extra fields not owned by RideManager, merged in at encode time.
struct RideDataExtras {
    uint8_t battery = 0;
    int16_t temperature = 0;    // whole degrees, unit matches ride::UnitSystem convention (C or F)
    std::string weather;        // "sunny" | "cloudy" | "rainy" (lowercase, matches Weather codec)
    std::string music;          // track title, empty string if none
    std::string artist;         // empty string if none
};

// Emits the full field set documented in BLE_PROTOCOL.md §3.3 (state,
// speed, avgSpeed, maxSpeed, distance, distanceRemaining, tripTimeSec,
// movingTimeSec, segmentElapsedSec, calories, cadence, heartRate,
// elevationM, battery, temperature, weather, music, artist, units,
// lastKmCrossed, timestamp). cadence/heartRate/elevationM serialize as
// JSON null when the optional is unset.
std::string encodeRideData(const rd::ride::RideSnapshot& snap, const RideDataExtras& extras);

}  // namespace rd::ble::codec
