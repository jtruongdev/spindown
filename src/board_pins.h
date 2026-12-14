#pragma once

// Waveshare ESP32-S3-Knob-Touch-LCD-1.8 (ESP32-S3 side)

// Display (QSPI)
#define PIN_LCD_CS     14
#define PIN_LCD_PCLK   13
#define PIN_LCD_D0     15
#define PIN_LCD_D1     16
#define PIN_LCD_D2     17
#define PIN_LCD_D3     18
#define PIN_LCD_RST    21
#define PIN_LCD_BL     47

// I2C (touch)
#define PIN_I2C_SDA    11
#define PIN_I2C_SCL    12
#define CST816_ADDR    0x15

// Knob
#define PIN_KNOB_A     8
#define PIN_KNOB_B     7

// Battery voltage (1:2 divider)
#define PIN_BAT_ADC    1
