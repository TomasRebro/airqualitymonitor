// Shows Sensirion SEN63C air quality readings on a Good Display GDEY0154D67
// e-paper panel (1.54", 200x200, SSD1681) driven by a Good Display ESP32-L.

#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <SensirionI2cSen63c.h>
#include <Wire.h>
#include <esp_sleep.h>

#include "battery.h"
#include "screen.h"

// Wiring fixed by the ESP32-L board, taken from Good Display's own example:
// https://github.com/gooddisplayshare/ESP32epdx
// SCK (GPIO18) and SDI (GPIO23) are the ESP32's default SPI pins.
constexpr int8_t EPD_BUSY = 13;
constexpr int8_t EPD_RES = 12;
constexpr int8_t EPD_DC = 14;
constexpr int8_t EPD_CS = 27;

// Pins labelled SDA and SCL on the ESP32-L.
constexpr int I2C_SDA = 21;
constexpr int I2C_SCL = 22;
// TEMPORARY: 10 kHz only until 10 kohm pull-up resistors are fitted from SDA
// and SCL to 3V3. For now the bus relies on the ESP32's weak internal pull-ups,
// which need a slow clock. Raise this to 100000 (the SEN63C's maximum) once the
// resistors are in place.
constexpr uint32_t I2C_FREQUENCY_HZ = 10000;

// The ESP32-L can't measure a battery, so no indicator is shown. On the custom
// board (hardware/pcb) set these to 0 and 1.
constexpr int BATTERY_ADC = -1;  // Half the battery voltage.
constexpr int USB_POWER_N = -1;  // Low when USB power is present.

constexpr uint32_t READ_INTERVAL_MS = 5000;
constexpr uint32_t DRAW_INTERVAL_MS = 30000;
// Partial refreshes don't flicker but leave ghosting, so clear it regularly.
constexpr int DRAWS_PER_FULL_REFRESH = 10;

GxEPD2_BW<GxEPD2_154_GDEY0154D67, GxEPD2_154_GDEY0154D67::HEIGHT> display(
    GxEPD2_154_GDEY0154D67(EPD_CS, EPD_DC, EPD_RES, EPD_BUSY));
SensirionI2cSen63c sensor;
BatteryTracker batteryTracker;

bool sensorRunning = false;

String formatPm(uint16_t raw) {
  return raw == UNKNOWN_PM ? String("--") : String(raw / 10.0f, 1);
}

String formatScaled(int16_t raw, float scale) {
  return raw == UNKNOWN_INT16 ? String("--") : String(raw / scale, 1);
}

String formatCo2(int16_t raw) {
  return raw == UNKNOWN_INT16 ? String("--") : String(raw);
}

bool succeeded(const char* action, int16_t error) {
  if (error == 0) return true;
  char message[64];
  errorToString(error, message, sizeof(message));
  Serial.printf("SEN63C %s failed: %s\n", action, message);
  return false;
}

bool startSensor() {
  if (!succeeded("reset", sensor.deviceReset())) return false;

  int8_t serialNumber[32] = {0};
  if (!succeeded("serial number read",
                 sensor.getSerialNumber(serialNumber, sizeof(serialNumber)))) {
    return false;
  }
  Serial.printf("SEN63C found, serial number %s\n",
                reinterpret_cast<const char*>(serialNumber));

  return succeeded("start", sensor.startContinuousMeasurement());
}

bool readSensor(Readings& r) {
  return succeeded("read", sensor.readMeasuredValuesAsIntegers(
                               r.pm1, r.pm2_5, r.pm4, r.pm10, r.humidity,
                               r.temperature, r.co2));
}

void logReadings(const Readings& r) {
  Serial.printf(
      "CO2 %s ppm | %s C | %s %%RH | PM1 %s | PM2.5 %s | PM4 %s | PM10 %s "
      "ug/m3\n",
      formatCo2(r.co2).c_str(), formatScaled(r.temperature, 200).c_str(),
      formatScaled(r.humidity, 100).c_str(), formatPm(r.pm1).c_str(),
      formatPm(r.pm2_5).c_str(), formatPm(r.pm4).c_str(),
      formatPm(r.pm10).c_str());
}

#ifdef BATTERY_DEMO
// Steps through the battery screens, with the sensor's real readings.
constexpr uint32_t DEMO_STEP_MS = 30000;
constexpr Battery DEMO_STEPS[] = {
    {BatteryState::Normal, 70}, {BatteryState::Low, 12},
    {BatteryState::Critical, 4}, {BatteryState::Empty, 0},
    {BatteryState::UsbPower, 0},
};
constexpr int DEMO_STEP_COUNT = sizeof(DEMO_STEPS) / sizeof(DEMO_STEPS[0]);
RTC_DATA_ATTR int demoStep = 0;  // Survives the sleep in the empty step.

void nextDemoStep() { demoStep = (demoStep + 1) % DEMO_STEP_COUNT; }

Battery readBattery() {
  static uint32_t stepStart = millis();
  if (millis() - stepStart >= DEMO_STEP_MS) {
    nextDemoStep();
    stepStart = millis();
  }
  Serial.printf("Battery demo, step %d of %d\n", demoStep + 1, DEMO_STEP_COUNT);
  return DEMO_STEPS[demoStep];
}
#else
Battery readBattery() {
  if (BATTERY_ADC < 0) return {};
  constexpr int SAMPLES = 16;
  int sum = 0;
  for (int i = 0; i < SAMPLES; i++) sum += analogReadMilliVolts(BATTERY_ADC);
  const int millivolts = 2 * sum / SAMPLES;
  const bool usbPower = digitalRead(USB_POWER_N) == LOW;
  const Battery battery = batteryTracker.update(millivolts, usbPower);
  Serial.printf("Battery %d mV, about %d%%%s\n", millivolts,
                usbPower ? batteryPercent(millivolts) : battery.percent,
                usbPower ? ", on USB power" : "");
  return battery;
}
#endif

// Draws one screen, using a full refresh every DRAWS_PER_FULL_REFRESH draws or
// when asked to.
template <typename DrawContent>
void refreshDisplay(DrawContent drawContent, bool fullRefresh = false) {
  static int drawCount = 0;
  if (fullRefresh) drawCount = 0;
  if (drawCount++ % DRAWS_PER_FULL_REFRESH == 0) {
    display.setFullWindow();
  } else {
    display.setPartialWindow(0, 0, display.width(), display.height());
  }

  display.firstPage();
  do {
    drawContent();
  } while (display.nextPage());
  display.powerOff();
}

// E-paper keeps its last image without power, so an empty monitor would go on
// showing old readings. Replace them, then sleep until USB is plugged in.
void stopUntilCharged() {
  Serial.println("Battery empty, sleeping until USB is plugged in");
  refreshDisplay([] { drawBatteryEmpty(display); }, true);
  display.hibernate();
  if (sensorRunning) succeeded("stop", sensor.stopMeasurement());
  Serial.flush();
#ifdef BATTERY_DEMO
  nextDemoStep();  // Wake up as if USB had been plugged in.
  esp_sleep_enable_timer_wakeup(DEMO_STEP_MS * 1000ULL);
#elif SOC_GPIO_SUPPORT_DEEPSLEEP_WAKEUP  // The ESP32-C6, not the ESP32.
  esp_deep_sleep_enable_gpio_wakeup(1ULL << USB_POWER_N,
                                    ESP_GPIO_WAKEUP_GPIO_LOW);
#endif
  esp_deep_sleep_start();  // Waking up restarts the program.
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nAir quality monitor starting");

  // 115200 turns on GxEPD2's diagnostics, including "Busy Timeout!".
  display.init(115200, true, 10, false);
  display.setRotation(0);

  if (USB_POWER_N >= 0) pinMode(USB_POWER_N, INPUT);

  Wire.begin(I2C_SDA, I2C_SCL, I2C_FREQUENCY_HZ);
  Serial.printf("I2C running at %u Hz\n", Wire.getClock());
  sensor.begin(Wire, SEN63C_I2C_ADDR_6B);
}

void loop() {
  static bool errorShown = false;
  static bool readingsShown = false;
  static bool co2Shown = false;
  static uint32_t lastDraw = 0;
  static BatteryState batteryShown = BatteryState::None;

  const Battery battery = readBattery();
  if (battery.state == BatteryState::Empty) stopUntilCharged();
  // Show a new battery state at once, for example when USB is plugged in. The
  // flicker of a full refresh also draws the eye to a warning.
  const bool batteryChanged = battery.state != batteryShown;

  Readings readings;
  if (!sensorRunning) {
    sensorRunning = startSensor();
    delay(1100);  // The first reading is ready after about a second.
  }
  if (sensorRunning) sensorRunning = readSensor(readings);

  if (!sensorRunning) {
    if (!errorShown || batteryChanged) {
      refreshDisplay([&battery] { drawSensorError(display, battery); },
                     batteryChanged);
      batteryShown = battery.state;
    }
    errorShown = true;
    readingsShown = false;
  } else {
    logReadings(readings);
    const bool co2Known = readings.co2 != UNKNOWN_INT16;
    // Draw early when CO2 first arrives instead of showing "--" for 30 s.
    if (!readingsShown || batteryChanged || (co2Known && !co2Shown) ||
        millis() - lastDraw >= DRAW_INTERVAL_MS) {
      refreshDisplay(
          [&] { drawReadings(display, readings, battery); }, batteryChanged);
      batteryShown = battery.state;
      lastDraw = millis();
      readingsShown = true;
      co2Shown = co2Known;
    }
    errorShown = false;
  }

  delay(READ_INTERVAL_MS);
}
