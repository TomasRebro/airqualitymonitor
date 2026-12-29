// Decides when the frontlight is on and how bright, from the button and time.
// It knows nothing about the hardware, so it also runs on a computer.
#pragma once

#include <stdint.h>

constexpr uint32_t LIGHT_TIMEOUT_MS = 60000;  // On the battery only.
constexpr uint32_t LIGHT_FADE_MS = 400;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 30;

class LightSwitch {
 public:
  // Call this every 10 ms or so. Returns the brightness from 0 to 1.
  float update(bool buttonDown, bool usbPower, uint32_t nowMs);

 private:
  bool on_ = false;
  bool wasDown_ = false;   // After debouncing.
  bool lastDown_ = false;  // Before debouncing.
  bool started_ = false;
  uint32_t changedMs_ = 0;    // When the button last changed.
  uint32_t onSinceMs_ = 0;    // Restarted while USB power is present.
  uint32_t lastUpdateMs_ = 0;
  float level_ = 0;
};
