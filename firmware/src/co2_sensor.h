// The Sensirion SCD41 CO2 sensor on the custom board. It measures once when
// asked and draws little in between.
#pragma once

#include <Arduino.h>

constexpr uint32_t CO2_MEASUREMENT_MS = 5000;

struct Co2Reading {
  int16_t co2;          // ppm
  int16_t temperature;  // C x 200, like the SEN63C
  int16_t humidity;     // % x 100, like the SEN63C
};

// After power-up or turnOffCo2Sensor() only: ends whatever the sensor was doing
// and sets it up.
bool setUpCo2Sensor();
// Uses next to no power until the next setUpCo2Sensor().
void turnOffCo2Sensor();
bool startCo2Measurement();
// Call this CO2_MEASUREMENT_MS after starting.
bool readCo2Measurement(Co2Reading& reading);
