#include "RideDataCodec.h"

#include <ArduinoJson.h>

namespace rd::ble::codec {

std::string encodeRideData(const rd::ride::RideSnapshot& snap, const RideDataExtras& extras) {
    // Note: `zone` is intentionally NOT transmitted — it is not part of the
    // documented §3.3 field set. Both firmware and mobile apps derive the
    // speed zone independently from `speed` using the shared thresholds in
    // docs/DESIGN_SPEC.md, so it stays out of the wire payload.
    JsonDocument doc;

    // Floats are assigned directly (not pre-formatted strings) so this file
    // has no dependency on Arduino's String class and builds cleanly under
    // the `native` test env. ArduinoJson serializes them with the shortest
    // round-trip representation (e.g. 22.4f -> "22.4"); JSON numbers carry
    // no fixed decimal-place semantics, so receivers parse them the same
    // either way.
    doc["state"] = rd::ride::rideStateToString(snap.state);
    doc["speed"] = snap.speed;
    doc["avgSpeed"] = snap.avgSpeed;
    doc["maxSpeed"] = snap.maxSpeed;
    doc["distance"] = snap.distance;
    doc["distanceRemaining"] = snap.distanceRemaining;
    doc["tripTimeSec"] = snap.tripTimeSec;
    doc["movingTimeSec"] = snap.movingTimeSec;
    doc["segmentElapsedSec"] = snap.segmentElapsedSec;
    doc["calories"] = snap.calories;

    if (snap.cadence.has_value()) {
        doc["cadence"] = *snap.cadence;
    } else {
        doc["cadence"] = nullptr;
    }
    if (snap.heartRate.has_value()) {
        doc["heartRate"] = *snap.heartRate;
    } else {
        doc["heartRate"] = nullptr;
    }
    if (snap.elevationM.has_value()) {
        doc["elevationM"] = *snap.elevationM;
    } else {
        doc["elevationM"] = nullptr;
    }

    doc["battery"] = extras.battery;
    doc["temperature"] = extras.temperature;
    doc["weather"] = extras.weather;
    doc["music"] = extras.music;
    doc["artist"] = extras.artist;
    doc["units"] = rd::ride::unitSystemToString(snap.units);
    doc["lastKmCrossed"] = snap.lastKmCrossed;
    doc["timestamp"] = snap.timestamp;

    std::string out;
    serializeJson(doc, out);
    return out;
}

}  // namespace rd::ble::codec
