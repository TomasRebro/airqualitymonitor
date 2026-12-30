#include "power.h"

#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_sleep.h>

#include "config.h"
#include "light.h"

bool onUsbPower() {
  return USB_POWER_N >= 0 && digitalRead(USB_POWER_N) == LOW;
}

bool wokenByButton() {
#if SOC_GPIO_SUPPORT_DEEPSLEEP_WAKEUP  // The ESP32-C6, not the ESP32.
  return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO &&
         (esp_sleep_get_gpio_wakeup_status() >> LIGHT_BUTTON_N & 1);
#else
  return false;
#endif
}

void powerSensor(bool on) {
  const auto pin = static_cast<gpio_num_t>(SENSOR_ENABLE_N);
  gpio_hold_dis(pin);
  pinMode(SENSOR_ENABLE_N, OUTPUT);
  digitalWrite(SENSOR_ENABLE_N, on ? LOW : HIGH);
  if (on) gpio_hold_en(pin);
}

void waitAsleep(uint32_t ms) {
  const uint32_t start = millis();
  for (;;) {
    const uint32_t passed = millis() - start;
    if (passed >= ms) return;
    const uint32_t left = ms - passed;
    // Sleep would stop the light, and the USB port.
    if (isLightOn() || onUsbPower() || digitalRead(LIGHT_BUTTON_N) == LOW) {
      delay(min<uint32_t>(left, 50));
      continue;
    }
    Serial.flush();
    const auto button = static_cast<gpio_num_t>(LIGHT_BUTTON_N);
    gpio_wakeup_enable(button, GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    esp_sleep_enable_timer_wakeup(left * 1000ULL);
    esp_light_sleep_start();
    gpio_wakeup_disable(button);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  }
}

void deepSleep(uint32_t maxSeconds, bool wakeOnButton) {
  Serial.flush();
  if (maxSeconds > 0) esp_sleep_enable_timer_wakeup(maxSeconds * 1000000ULL);
#if SOC_GPIO_SUPPORT_DEEPSLEEP_WAKEUP
  uint64_t pins = 1ULL << USB_POWER_N;
  if (wakeOnButton) pins |= 1ULL << LIGHT_BUTTON_N;
  esp_deep_sleep_enable_gpio_wakeup(pins, ESP_GPIO_WAKEUP_GPIO_LOW);
#endif
  esp_deep_sleep_start();
}
