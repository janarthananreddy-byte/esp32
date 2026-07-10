// Color tokens + shared LVGL style objects, mirroring docs/DESIGN_SPEC.md's
// token table exactly (hex values). Device-only (lvgl.h); not compiled
// under `native`.
#pragma once

#include <lvgl.h>

namespace rd::ui::theme {

// ===========================================================================
// Color tokens — docs/DESIGN_SPEC.md "Design Tokens" table. Keep these hex
// values byte-for-byte in sync with that table.
// ===========================================================================
namespace color {
constexpr uint32_t BACKGROUND       = 0x000000;
constexpr uint32_t CARD_SURFACE     = 0x141518;
constexpr uint32_t TRACK_SURFACE    = 0x1d1e22;
constexpr uint32_t RING_TICK_TRACK  = 0x26272c;
constexpr uint32_t DIVIDER          = 0x26262a;
constexpr uint32_t TEXT_PRIMARY     = 0xf4f2ec;
constexpr uint32_t TEXT_SECONDARY   = 0x9a9d9a;
constexpr uint32_t TEXT_TERTIARY    = 0x5a5d62;
constexpr uint32_t IDLE_DOT         = 0x3a3d42;
constexpr uint32_t ACCENT_DEFAULT   = 0x4cc38a;
constexpr uint32_t ACCENT_ALT_1     = 0xff7a2f;
constexpr uint32_t ACCENT_ALT_2     = 0x5a9bff;
constexpr uint32_t ACCENT_ALT_3     = 0xd7ff3e;
constexpr uint32_t ACCENT_PRESSED   = 0x5ad49a;  // lightened default accent, hover/press state
constexpr uint32_t ZONE_EASY        = 0xffc53d;
constexpr uint32_t ZONE_STEADY      = 0x4cc38a;
constexpr uint32_t ZONE_FAST        = 0xff5c3a;
constexpr uint32_t BLUETOOTH_BLUE   = 0x5a9bff;
constexpr uint32_t BT_ICON_BG       = 0x10233f;
constexpr uint32_t CLOUD_GRAY       = 0xaeb4bc;
constexpr uint32_t CONNECTING_YELLOW = 0xffc53d;
constexpr uint32_t CONNECTED_GREEN  = 0x4cc38a;
}  // namespace color

inline lv_color_t hex(uint32_t rgb) { return lv_color_hex(rgb); }

// Radii — docs/DESIGN_SPEC.md "Radii": list rows 14px, buttons/status dots
// fully round.
constexpr int32_t RADIUS_LIST_ROW = 14;

// ===========================================================================
// Runtime accent color (Settings `accentColor`, docs/BLE_PROTOCOL.md §3.6).
// Screens read this via accentColor() rather than baking the default into
// a shared lv_style_t, so a Settings change just needs each screen's
// refresh() to re-apply color to the handful of objects that use it
// (zone-independent accent uses: SEGMENT stat, start button, BT ON value).
// ===========================================================================
void setAccentColor(uint32_t rgb888);
lv_color_t accentColor();
lv_color_t accentColorPressed();

// Returns the token color for a ride zone (rd::ride::SpeedZone int value:
// 0=Easy,1=Steady,2=Fast) -- kept as a raw int to avoid a ui/theme ->
// ride/ header dependency; callers pass rd::ride::SpeedZone cast to int.
lv_color_t zoneColor(int zoneIndex);

// ===========================================================================
// Shared styles, initialized once from ui_manager's startup. Non-accent
// tokens only (see comment above) so they never need runtime mutation.
// ===========================================================================
struct SharedStyles {
    lv_style_t screenBg;     // BACKGROUND fill, applied to every screen root
    lv_style_t card;          // CARD_SURFACE bg, RADIUS_LIST_ROW radius (settings/BT rows)
    lv_style_t cardPressed;    // TRACK_SURFACE bg, same radius (row press/hover state)
    lv_style_t divider;         // 1px DIVIDER line
    lv_style_t labelPrimary;     // TEXT_PRIMARY, Archivo-weight body text
    lv_style_t labelSecondary;    // TEXT_SECONDARY
    lv_style_t labelTertiary;      // TEXT_TERTIARY
    lv_style_t microLabel;          // 10-13px, letter-spacing, uppercase secondary text
};

void init();
SharedStyles& styles();

}  // namespace rd::ui::theme
