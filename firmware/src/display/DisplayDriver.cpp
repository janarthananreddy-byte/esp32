#include "DisplayDriver.h"

#include <driver/gpio.h>
#include <driver/ledc.h>
#include <driver/spi_master.h>
#include <esp_lcd_panel_io.h>

#include "../../include/config.h"
#include "../utils/Logger.h"

namespace rd::display {

namespace {
constexpr const char* TAG = "DisplayDriver";

// --- QSPI init sequence -----------------------------------------------------
// See this file's header comment: this is a best-effort ST77916-family
// init table, NOT a vendor-verified dump. {cmd, {params...}, param_len,
// delay_ms}. A delay_ms of 0xFF means "no extra params, just delay after".
struct InitCmd {
    uint8_t cmd;
    const uint8_t* params;
    size_t paramLen;
    uint8_t delayMs;
};

constexpr uint8_t kSlpOut = 0x11;
constexpr uint8_t kMadctl = 0x36;
constexpr uint8_t kMadctlParam[] = {0x00};
constexpr uint8_t kColmod = 0x3A;
constexpr uint8_t kColmodParam[] = {0x55};  // RGB565
constexpr uint8_t kInvOn = 0x21;
constexpr uint8_t kDispOn = 0x29;

const InitCmd kInitCmds[] = {
    {kSlpOut, nullptr, 0, 120},
    {kMadctl, kMadctlParam, 1, 0},
    {kColmod, kColmodParam, 1, 0},
    {kInvOn, nullptr, 0, 0},
    {kDispOn, nullptr, 0, 20},
};
}  // namespace

bool DisplayDriver::begin() {
    // QSPI bus: for quad-mode transactions, ESP-IDF maps
    // mosi->D0, miso->D1, quadwp->D2, quadhd->D3.
    spi_bus_config_t busCfg{};
    busCfg.sclk_io_num = pins::LCD_SCLK;
    busCfg.mosi_io_num = pins::LCD_D0;
    busCfg.miso_io_num = pins::LCD_D1;
    busCfg.quadwp_io_num = pins::LCD_D2;
    busCfg.quadhd_io_num = pins::LCD_D3;
    busCfg.max_transfer_sz = display::WIDTH * display::HEIGHT * 2;  // one full RGB565 frame

    esp_err_t err = spi_bus_initialize(SPI2_HOST, &busCfg, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        RD_LOGE(TAG, "spi_bus_initialize failed: %d", err);
        return false;
    }

    // This panel has no dedicated D/C GPIO (see docs/WIRING.md -- only
    // SCLK/CS/D0-3/RST/TE/BL are wired); command vs. data is encoded in
    // the QSPI transaction's address phase instead, which is why
    // dc_gpio_num is GPIO_NUM_NC and quad_mode is set below.
    esp_lcd_panel_io_spi_config_t ioCfg{};
    ioCfg.cs_gpio_num = pins::LCD_CS;
    ioCfg.dc_gpio_num = GPIO_NUM_NC;
    ioCfg.spi_mode = 0;
    ioCfg.pclk_hz = 40 * 1000 * 1000;
    ioCfg.trans_queue_depth = 10;
    ioCfg.lcd_cmd_bits = 32;   // {0x02, cmd, 0x00, 0x00} command phase
    ioCfg.lcd_param_bits = 8;
    ioCfg.flags.quad_mode = 1;

    // esp_lcd_spi_bus_handle_t is ESP-IDF's typedef for the SPI host used
    // as an esp_lcd bus handle -- no cast needed, SPI2_HOST is already the
    // right underlying type.
    err = esp_lcd_new_panel_io_spi(SPI2_HOST, &ioCfg, &ioHandle_);
    if (err != ESP_OK) {
        RD_LOGE(TAG, "esp_lcd_new_panel_io_spi failed: %d", err);
        return false;
    }

    if (pins::LCD_RST >= 0) {
        gpio_config_t rstCfg{};
        rstCfg.pin_bit_mask = 1ULL << pins::LCD_RST;
        rstCfg.mode = GPIO_MODE_OUTPUT;
        gpio_config(&rstCfg);
        gpio_set_level(static_cast<gpio_num_t>(pins::LCD_RST), 0);
        vTaskDelay(pdMS_TO_TICKS(10));
        gpio_set_level(static_cast<gpio_num_t>(pins::LCD_RST), 1);
        vTaskDelay(pdMS_TO_TICKS(120));
    }

    for (const InitCmd& c : kInitCmds) {
        esp_lcd_panel_io_tx_param(ioHandle_, c.cmd, c.params, c.paramLen);
        if (c.delayMs) vTaskDelay(pdMS_TO_TICKS(c.delayMs));
    }

    // Backlight PWM.
    ledc_timer_config_t timerCfg{};
    timerCfg.speed_mode = LEDC_LOW_SPEED_MODE;
    timerCfg.timer_num = LEDC_TIMER_0;
    timerCfg.duty_resolution = static_cast<ledc_timer_bit_t>(display::LEDC_BACKLIGHT_RES_BITS);
    timerCfg.freq_hz = display::LEDC_BACKLIGHT_FREQ_HZ;
    timerCfg.clk_cfg = LEDC_AUTO_CLK;
    ledc_timer_config(&timerCfg);

    ledc_channel_config_t chCfg{};
    chCfg.gpio_num = pins::LCD_BL;
    chCfg.speed_mode = LEDC_LOW_SPEED_MODE;
    chCfg.channel = static_cast<ledc_channel_t>(display::LEDC_BACKLIGHT_CHANNEL);
    chCfg.timer_sel = LEDC_TIMER_0;
    chCfg.duty = 0;
    ledc_channel_config(&chCfg);

    initialized_ = true;
    RD_LOGI(TAG, "display init complete");
    return true;
}

void DisplayDriver::drawBitmap(int x1, int y1, int x2, int y2, const void* pixelData) {
    if (!initialized_) return;

    // Column/row address set (0x2A/0x2B) + memory write (0x2C) -- standard
    // MIPI DCS commands, still valid over this panel's QSPI command phase.
    uint8_t colParams[4] = {static_cast<uint8_t>(x1 >> 8), static_cast<uint8_t>(x1 & 0xFF),
                             static_cast<uint8_t>((x2 - 1) >> 8), static_cast<uint8_t>((x2 - 1) & 0xFF)};
    uint8_t rowParams[4] = {static_cast<uint8_t>(y1 >> 8), static_cast<uint8_t>(y1 & 0xFF),
                             static_cast<uint8_t>((y2 - 1) >> 8), static_cast<uint8_t>((y2 - 1) & 0xFF)};
    esp_lcd_panel_io_tx_param(ioHandle_, 0x2A, colParams, sizeof(colParams));
    esp_lcd_panel_io_tx_param(ioHandle_, 0x2B, rowParams, sizeof(rowParams));

    const size_t byteCount = static_cast<size_t>(x2 - x1) * static_cast<size_t>(y2 - y1) * 2;
    esp_lcd_panel_io_tx_color(ioHandle_, 0x2C, pixelData, byteCount);
}

void DisplayDriver::setBacklightPercent(uint8_t pct) {
    if (pct > 100) pct = 100;
    const uint32_t maxDuty = (1u << display::LEDC_BACKLIGHT_RES_BITS) - 1;
    const uint32_t duty = (maxDuty * pct) / 100;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, static_cast<ledc_channel_t>(display::LEDC_BACKLIGHT_CHANNEL), duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, static_cast<ledc_channel_t>(display::LEDC_BACKLIGHT_CHANNEL));
}

void DisplayDriver::sleep() {
    if (!initialized_) return;
    esp_lcd_panel_io_tx_param(ioHandle_, 0x10 /* SLPIN */, nullptr, 0);
}

void DisplayDriver::wake() {
    if (!initialized_) return;
    esp_lcd_panel_io_tx_param(ioHandle_, 0x11 /* SLPOUT */, nullptr, 0);
}

}  // namespace rd::display
