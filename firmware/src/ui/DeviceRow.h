// Shared BLE-peer-row types used by both ui_manager (the public
// updateBluetoothList API) and ui/screens/BluetoothScreen (the widget that
// renders them). Split into its own header so the two don't form an
// include cycle (ui_manager.h includes screens/BluetoothScreen.h for its
// Handles type, and BluetoothScreen.h needs these types -- if they lived
// in ui_manager.h directly, BluetoothScreen.h's #include of ui_manager.h
// would be a no-op the first time through due to #pragma once, since
// ui_manager.h's own include of BluetoothScreen.h happens before these
// definitions would otherwise appear in that file).
#pragma once

namespace rd::ui {

// A discovered/paired BLE peer shown on the Bluetooth screen (docs/
// DESIGN_SPEC.md #5). Populated by bluetooth/GattServer's bonding state
// (real central-role scanning of third-party sensors is a future
// extension per docs/FUTURE_EXTENSIONS.md "Multi-device support" -- today
// this list reflects the phone connection plus any bonded accessory
// placeholders the product wants to surface).
enum class DeviceConnState { Idle, Connecting, Connected };

struct DeviceRow {
    const char* name;
    DeviceConnState state;
};

}  // namespace rd::ui
