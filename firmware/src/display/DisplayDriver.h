// DisplayDriver — QSPI panel bring-up (ST77916-class, per docs/WIRING.md)
// + LEDC backlight control. Wraps ESP-IDF's esp_lcd component (available
// from the Arduino framework since arduino-esp32 sits directly on
// ESP-IDF).
//
// NOTE (flag for review): the exact panel init command/parameter table
// below is a *generic* ST77916-family sequence assembled from public
// reference drivers, not a byte-for-byte vendor datasheet dump -- swap
// `kInitCmds` for your exact panel vendor's init sequence if the display
// doesn't come up (wrong gamma/inversion/color-order is the most common
// symptom of a slightly-off init table on this panel family). Geometry
// (412x412, offsets) and the QSPI 4-data-line bus wiring are correct per
// docs/WIRING.md regardless.
#pragma once

#include <cstdint>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>

namespace rd::display {

class DisplayDriver {
public:
    bool begin();

    // Pushes `pixelData` (RGB565, little-endian, w*h*2 bytes) into the
    // panel's window [x1,y1]-[x2,y2]. Called from LvglPort's flush
    // callback; safe to call from lvglTask only.
    void drawBitmap(int x1, int y1, int x2, int y2, const void* pixelData);

    // 0-100 %, mapped onto the LEDC PWM channel on pins::LCD_BL.
    void setBacklightPercent(uint8_t pct);

    // Panel sleep/wake for the auto-sleep power state (docs/WIRING.md:
    // "backlight off + panel sleep command").
    void sleep();
    void wake();

    esp_lcd_panel_handle_t panelHandle() const { return panel_; }

private:
    esp_lcd_panel_io_handle_t ioHandle_ = nullptr;
    esp_lcd_panel_handle_t panel_ = nullptr;
    bool initialized_ = false;
};

}  // namespace rd::display
