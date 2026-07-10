# Wiring Reference

Target board: any ESP32-S3 dev board (≥4MB flash, ≥2MB PSRAM recommended)
driving a Waveshare-class 1.47" round LCD (412×412, SPI, e.g. ST77916/
QSPI panel) — adjust pins in `firmware/include/config.h` to match your exact
carrier board; the values below match the reference Waveshare
ESP32-S3-LCD-1.47 module.

## Display (QSPI)

| Signal | ESP32-S3 GPIO | Notes |
|---|---|---|
| LCD_SCLK | GPIO40 | SPI clock |
| LCD_CS | GPIO42 | chip select |
| LCD_D0 (MOSI/SIO0) | GPIO46 | |
| LCD_D1 (SIO1) | GPIO45 | |
| LCD_D2 (SIO2) | GPIO47 | |
| LCD_D3 (SIO3) | GPIO48 | |
| LCD_RST | GPIO39 | active low |
| LCD_TE | GPIO38 | tearing-effect (optional) |
| LCD_BL (backlight, PWM) | GPIO41 | LEDC channel, brightness control |

## Input

| Signal | ESP32-S3 GPIO | Notes |
|---|---|---|
| Push button (power/select) | GPIO0 | active low, internal pull-up, long-press = power toggle |
| Rotary encoder A (optional) | GPIO2 | |
| Rotary encoder B (optional) | GPIO3 | |
| Rotary encoder push (optional) | GPIO4 | |

## Sensors

| Signal | ESP32-S3 GPIO | Notes |
|---|---|---|
| Speed reed/hall sensor | GPIO5 | interrupt-driven, falling edge |
| Battery voltage sense (ADC) | GPIO1 (ADC1_CH0) | via resistor divider (2:1), see `battery/BatteryMonitor.cpp` for scaling |
| Charge detect (optional, from charger IC STAT pin) | GPIO6 | active low = charging |
| GPS module RX/TX (optional, UART1) | GPIO17 (TX from ESP32) / GPIO18 (RX to ESP32) | NMEA @ 9600–38400 baud |
| Piezo/buzzer (optional, km-chime) | GPIO7 | PWM tone |

## Power

- Li-ion/LiPo single cell (3.7V nominal) through a standard TP4056-class
  charge/protection IC into the board's `BAT`/`VBAT` pin.
- ESP32-S3 deep-sleep current target < 20µA with display fully powered
  down (backlight off + panel sleep command) for the "auto sleep" power
  state; wake via button (RTC GPIO) interrupt.

## Notes

- Exact pin numbers are **placeholders for the reference carrier**; every
  pin is defined once in `firmware/include/config.h` as a named constant —
  change them there, not throughout the codebase, when porting to a
  different board revision.
- SPI bus is dedicated to the display (QSPI, 4 data lines); sensors/GPS use
  separate GPIO/UART so there is no bus contention affecting frame timing.
