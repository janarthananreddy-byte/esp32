// Holds the latest Weather payload pushed from the phone (docs/BLE_PROTOCOL.md
// §3.7) and exposes it to the UI (dashboard status row). Header-only: it's
// a thin typed holder, not worth splitting into a .cpp.
#pragma once

#include "../bluetooth/codecs/WeatherCodec.h"

namespace rd::weather {

class WeatherState {
public:
    void apply(const rd::ble::codec::WeatherData& data) {
        data_ = data;
        hasData_ = true;
    }

    bool hasData() const { return hasData_; }
    const rd::ble::codec::WeatherData& current() const { return data_; }

private:
    rd::ble::codec::WeatherData data_;
    bool hasData_ = false;  // dashboard shows nothing in the weather glyph slot until first push
};

}  // namespace rd::weather
