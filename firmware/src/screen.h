// Draws the "Maison" screen, a fine-stationery layout: square for the 1.54"
// display (screen.cpp), or round for the 4.2" one when ROUND_SCREEN is defined
// (screen_round.cpp).
// It draws to any Adafruit_GFX target and knows nothing about the hardware.
#pragma once

#include <Adafruit_GFX.h>

#include "battery.h"

// Raw values the SEN63C returns while a reading is unknown. CO2 stays unknown
// for up to 24 s after the measurement starts.
constexpr uint16_t UNKNOWN_PM = 0xFFFF;
constexpr int16_t UNKNOWN_INT16 = 0x7FFF;

struct Readings {
  uint16_t pm1, pm2_5, pm4, pm10;  // ug/m3 x 10
  int16_t humidity;                // % x 100
  int16_t temperature;             // C x 200
  int16_t co2;                     // ppm
};

void drawReadings(Adafruit_GFX& gfx, const Readings& readings,
                  const Battery& battery);
// While the sensors get ready. Call it with step 0, 1, 2 and so on, for as long
// as it takes. sunrise.h says when the opening is complete. thanks is for when
// someone turns the monitor on, for example after shipping.
void drawStartingUp(Adafruit_GFX& gfx, int step, const Battery& battery,
                    bool thanks);
void drawSensorError(Adafruit_GFX& gfx, const Battery& battery);
// For shipping and storage: how to turn the monitor on.
void drawTurnedOff(Adafruit_GFX& gfx);
void drawBatteryEmpty(Adafruit_GFX& gfx);
