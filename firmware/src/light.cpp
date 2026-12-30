#include "light.h"

#include <Arduino.h>

#include "config.h"
#include "light_switch.h"

namespace {

// Highest brightness, from 0 to 1. At 1 the LEDs get 11 mA; they allow 15 mA.
constexpr float LIGHT_LEVEL = 0.7f;
// The driver chip needs at least 6.5 kHz. This is also too high to hear.
constexpr uint32_t PWM_HZ = 20000;
constexpr int PWM_BITS = 10;
constexpr int PWM_CHANNEL = 0;

constexpr uint32_t TURN_OFF_HOLD_MS = 10000;

TaskHandle_t task = nullptr;
volatile bool lit = false;
volatile bool turnOffAsked = false;
LightSwitch light;

void setDuty(uint32_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LIGHT_PWM, duty);
#else
  ledcWrite(PWM_CHANNEL, duty);
#endif
}

// Runs beside loop(), which is busy for seconds at a time, so the button always
// responds at once.
void lightTask(void*) {
  for (;;) {
    const bool pressed = digitalRead(LIGHT_BUTTON_N) == LOW;
    const bool usbPower = USB_POWER_N >= 0 && digitalRead(USB_POWER_N) == LOW;
    const float level = light.update(pressed, usbPower, millis());
    lit = light.isOn();
    if (light.heldFor(TURN_OFF_HOLD_MS)) turnOffAsked = true;
    // Squared, because the eye sees dim light as brighter than it is.
    setDuty(lroundf(level * level * LIGHT_LEVEL * ((1 << PWM_BITS) - 1)));
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

}  // namespace

void startLight(bool on, bool countHold) {
  if (LIGHT_PWM < 0) return;
  pinMode(LIGHT_BUTTON_N, INPUT_PULLUP);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(LIGHT_PWM, PWM_HZ, PWM_BITS);
#else
  ledcSetup(PWM_CHANNEL, PWM_HZ, PWM_BITS);
  ledcAttachPin(LIGHT_PWM, PWM_CHANNEL);
#endif
  setDuty(0);
  lit = on;
  light = LightSwitch(on, countHold);
  xTaskCreate(lightTask, "light", 3072, nullptr, 2, &task);
}

bool isLightOn() { return lit; }

bool isTurnOffAsked() { return turnOffAsked; }

void stopLight() {
  if (task == nullptr) return;
  vTaskDelete(task);
  task = nullptr;
  lit = false;
  setDuty(0);
}
