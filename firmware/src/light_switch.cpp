#include "light_switch.h"

#include <algorithm>

float LightSwitch::update(bool buttonDown, bool usbPower, uint32_t nowMs) {
  if (!started_) {
    // A button held during power-up is for download mode, not for the light.
    started_ = true;
    wasDown_ = lastDown_ = buttonDown;
    holding_ = holding_ && buttonDown;
    changedMs_ = lastUpdateMs_ = onSinceMs_ = downSinceMs_ = nowMs;
  }

  if (buttonDown != lastDown_) {
    lastDown_ = buttonDown;
    changedMs_ = nowMs;
  }
  if (buttonDown != wasDown_ && nowMs - changedMs_ >= BUTTON_DEBOUNCE_MS) {
    wasDown_ = holding_ = buttonDown;
    downSinceMs_ = nowMs;
    if (buttonDown) {
      on_ = !on_;
      onSinceMs_ = nowMs;
    }
  }

  if (usbPower) onSinceMs_ = nowMs;
  if (on_ && nowMs - onSinceMs_ >= LIGHT_TIMEOUT_MS) on_ = false;

  const float step =
      static_cast<float>(nowMs - lastUpdateMs_) / LIGHT_FADE_MS;
  lastUpdateMs_ = nowMs;
  level_ = on_ ? std::min(1.0f, level_ + step) : std::max(0.0f, level_ - step);
  return level_;
}
