#include "i2c_bus.h"

namespace {
int currentSda = -1;
int currentScl = -1;
}  // namespace

void useI2cBus(int sda, int scl, uint32_t frequencyHz) {
  if (sda == currentSda) return;
  releaseI2cBus();
  Wire.begin(sda, scl, frequencyHz);
  currentSda = sda;
  currentScl = scl;
}

void releaseI2cBus() {
  if (currentSda < 0) return;
  Wire.end();
  pinMode(currentSda, INPUT);
  pinMode(currentScl, INPUT);
  currentSda = currentScl = -1;
}
