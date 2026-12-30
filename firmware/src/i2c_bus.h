// The ESP32-C6 has one full I2C controller, but the custom board has two buses:
// the SEN63C's loses its pull-up resistors while that sensor is switched off.
// So the controller moves to the bus that is needed.
#pragma once

#include <Wire.h>

void useI2cBus(int sda, int scl, uint32_t frequencyHz);
// Lets go of the pins, so that they don't feed a sensor without power.
void releaseI2cBus();
