// The pins and the display of each supported board. platformio.ini chooses one.
#pragma once

#include <GxEPD2_BW.h>

#ifdef ROUND_SCREEN
// 4.2", 400x300, SSD1683. The FL02 version with a frontlight works the same.
using Panel = GxEPD2_420_GDEY042T81;
#else
using Panel = GxEPD2_154_GDEY0154D67;  // 1.54", 200x200, SSD1681.
#endif

#ifdef MONITOR_BOARD
// The custom board with an ESP32-C6, revision 3: hardware/pcb.
constexpr int8_t EPD_BUSY = 18;
constexpr int8_t EPD_RES = 19;
constexpr int8_t EPD_DC = 20;
constexpr int8_t EPD_CS = 21;
constexpr int8_t EPD_SCK = 22;
constexpr int8_t EPD_SDI = 23;

constexpr int I2C_SDA = 6;
constexpr int I2C_SCL = 7;
constexpr uint32_t I2C_FREQUENCY_HZ = 100000;  // The SEN63C's maximum.
constexpr int SENSOR_ENABLE_N = 3;             // Low powers the SEN63C.

// The SCD41 CO2 sensor has its own bus and always has power.
constexpr int CO2_SDA = 4;
constexpr int CO2_SCL = 5;

constexpr int BATTERY_ADC = 0;  // Half the battery voltage.
constexpr int USB_POWER_N = 1;  // Low when USB power is present.

constexpr int LIGHT_PWM = 15;       // High turns the frontlight on.
constexpr int LIGHT_BUTTON_N = 2;   // Low when pressed.
#else
// Good Display ESP32-L. Its wiring, from Good Display's own example:
// https://github.com/gooddisplayshare/ESP32epdx
// SCK (GPIO18) and SDI (GPIO23) are the ESP32's default SPI pins.
constexpr int8_t EPD_BUSY = 13;
constexpr int8_t EPD_RES = 12;
constexpr int8_t EPD_DC = 14;
constexpr int8_t EPD_CS = 27;
constexpr int8_t EPD_SCK = -1;
constexpr int8_t EPD_SDI = -1;

// Pins labelled SDA and SCL on the ESP32-L.
constexpr int I2C_SDA = 21;
constexpr int I2C_SCL = 22;
// TEMPORARY: 10 kHz only until 10 kohm pull-up resistors are fitted from SDA
// and SCL to 3V3. For now the bus relies on the ESP32's weak internal pull-ups,
// which need a slow clock. Raise this to 100000 (the SEN63C's maximum) once the
// resistors are in place.
constexpr uint32_t I2C_FREQUENCY_HZ = 10000;
constexpr int SENSOR_ENABLE_N = -1;  // Always powered.

// No SCD41: the SEN63C measures everything.
constexpr int CO2_SDA = -1;
constexpr int CO2_SCL = -1;

// It can't measure a battery, so no indicator is shown.
constexpr int BATTERY_ADC = -1;
constexpr int USB_POWER_N = -1;

// It has no frontlight control.
constexpr int LIGHT_PWM = -1;
constexpr int LIGHT_BUTTON_N = -1;
#endif
