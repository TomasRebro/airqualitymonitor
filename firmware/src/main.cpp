// Shows Sensirion SEN63C air quality readings on a Good Display e-paper panel.
// config.h describes the supported boards and displays.
//
// The ESP32-L measures all the time. The custom board saves its batteries: it
// measures now and then, and sleeps in between.

#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <SPI.h>
#include <SensirionI2cSen63c.h>
#include <esp_system.h>
#include <sys/time.h>

#include "battery.h"
#include "co2_sensor.h"
#include "config.h"
#include "i2c_bus.h"
#include "light.h"
#include "power.h"
#include "screen.h"

// Measuring all the time, on the ESP32-L. The custom board also checks its
// battery this often while it is awake.
constexpr uint32_t READ_INTERVAL_MS = 5000;
constexpr uint32_t DRAW_INTERVAL_MS = 30000;

// Measuring now and then, on the custom board. The SCD41 calibrates itself for
// one measurement every 5 minutes, so adjust its calibration periods too when
// changing CO2_INTERVAL_S. PARTICLE_INTERVAL_S must be a multiple of it. The
// SEN63C uses most of the power: twice the interval, nearly twice the life.
constexpr uint32_t CO2_INTERVAL_S = 5 * 60;
constexpr uint32_t PARTICLE_INTERVAL_S = 10 * 60;
constexpr uint32_t PARTICLE_START_UP_MS = 30000;  // Until readings are stable.
constexpr int PARTICLE_SAMPLES = 5;               // One per second, averaged.

// Partial refreshes don't flicker but leave ghosting, so clear it regularly.
constexpr int DRAWS_PER_FULL_REFRESH = 10;

GxEPD2_BW<Panel, Panel::HEIGHT> display(
    Panel(EPD_CS, EPD_DC, EPD_RES, EPD_BUSY));
SensirionI2cSen63c sensor;

// RTC_DATA_ATTR keeps a value during deep sleep.
RTC_DATA_ATTR BatteryTracker batteryTracker;
RTC_DATA_ATTR int drawCount = 0;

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
  const bool usbPower = onUsbPower();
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
  stopLight();
  if (sensorRunning) succeeded("stop", sensor.stopMeasurement());
#ifdef BATTERY_DEMO
  nextDemoStep();  // Wake up as if USB had been plugged in.
  deepSleep(DEMO_STEP_MS / 1000, false);
#else
  deepSleep(0, false);
#endif
}

// ---- Measuring now and then: the custom board ----

struct Schedule {
  Readings readings;
  uint32_t nextCo2, nextParticles;  // In seconds, on the clock of now().
  BatteryState batteryShown;
};
RTC_DATA_ATTR Schedule schedule = {
    {UNKNOWN_PM, UNKNOWN_PM, UNKNOWN_PM, UNKNOWN_PM, UNKNOWN_INT16,
     UNKNOWN_INT16, UNKNOWN_INT16},
    0, 0, BatteryState::None};

// Seconds since power-up. Unlike millis(), this goes on during deep sleep.
uint32_t now() {
  timeval time;
  gettimeofday(&time, nullptr);
  return time.tv_sec;
}

void useParticleBus() { useI2cBus(I2C_SDA, I2C_SCL, I2C_FREQUENCY_HZ); }

bool startParticles() {
  powerSensor(true);
  delay(100);  // The sensor needs a moment to start.
  useParticleBus();
  return succeeded("start", sensor.startContinuousMeasurement());
}

bool readParticles(Readings& r) {
  useParticleBus();
  uint32_t sums[4] = {0};
  for (int i = 0; i < PARTICLE_SAMPLES; i++) {
    if (i > 0) waitAsleep(1000);
    // Its CO2, temperature and humidity need longer to settle. Not used.
    Readings sample;
    if (!readSensor(sample)) return false;
    const uint16_t values[] = {sample.pm1, sample.pm2_5, sample.pm4,
                               sample.pm10};
    for (int k = 0; k < 4; k++) {
      if (values[k] == UNKNOWN_PM) return false;
      sums[k] += values[k];
    }
  }
  const auto average = [&](int k) -> uint16_t {
    return (sums[k] + PARTICLE_SAMPLES / 2) / PARTICLE_SAMPLES;
  };
  r.pm1 = average(0);
  r.pm2_5 = average(1);
  r.pm4 = average(2);
  r.pm10 = average(3);
  return true;
}

void stopParticles() {
  releaseI2cBus();
  powerSensor(false);
}

void readCo2(Readings& r) {
  Co2Reading reading = {UNKNOWN_INT16, UNKNOWN_INT16, UNKNOWN_INT16};
  if (startCo2Measurement()) {
    waitAsleep(CO2_MEASUREMENT_MS);
    readCo2Measurement(reading);
  }
  r.co2 = reading.co2;
  r.temperature = reading.temperature;
  r.humidity = reading.humidity;
}

void drawSchedule(const Battery& battery) {
  const Readings& r = schedule.readings;
  // The flicker of a full refresh also draws the eye to a battery warning.
  const bool batteryChanged = battery.state != schedule.batteryShown;
  if (r.co2 == UNKNOWN_INT16 && r.pm2_5 == UNKNOWN_PM) {
    refreshDisplay([&] { drawSensorError(display, battery); }, batteryChanged);
  } else {
    refreshDisplay([&] { drawReadings(display, r, battery); }, batteryChanged);
  }
  schedule.batteryShown = battery.state;
}

void setUpSchedule(bool powerUp) {
  powerSensor(false);
  if (!powerUp) return;
  setUpCo2Sensor();
  readCo2(schedule.readings);  // The first one after power-up is less accurate.
}

void loopSchedule() {
  const Battery battery = readBattery();
  if (battery.state == BatteryState::Empty) stopUntilCharged();

  const uint32_t time = now();
  const bool co2Due = time >= schedule.nextCo2;
  const bool particlesDue = time >= schedule.nextParticles;
  if (co2Due) {
    Readings& r = schedule.readings;
    const uint32_t start = millis();
    const bool particles = particlesDue && startParticles();
    readCo2(r);
    schedule.nextCo2 = time + CO2_INTERVAL_S;
    if (particlesDue) {
      // After power-up, don't leave the screen empty for the half minute.
      if (r.pm2_5 == UNKNOWN_PM && r.co2 != UNKNOWN_INT16) {
        drawSchedule(battery);
      }
      const uint32_t passed = millis() - start;
      if (particles && passed < PARTICLE_START_UP_MS) {
        waitAsleep(PARTICLE_START_UP_MS - passed);
      }
      if (!particles || !readParticles(r)) {
        r.pm1 = r.pm2_5 = r.pm4 = r.pm10 = UNKNOWN_PM;
      }
      stopParticles();
      schedule.nextParticles = time + PARTICLE_INTERVAL_S;
    }
    logReadings(r);
  }
  if (co2Due || battery.state != schedule.batteryShown) drawSchedule(battery);

  // A button that is still down would end the sleep at once.
  if (isLightOn() || onUsbPower() || digitalRead(LIGHT_BUTTON_N) == LOW) {
    delay(READ_INTERVAL_MS);
    return;
  }
  display.hibernate();
  stopLight();
  const uint32_t next = schedule.nextCo2, after = now();
  deepSleep(next > after ? next - after : 1, true);
}

// ---- Measuring all the time: the ESP32-L ----

void setUpContinuous() {
  if (SENSOR_ENABLE_N >= 0) {
    pinMode(SENSOR_ENABLE_N, OUTPUT);
    digitalWrite(SENSOR_ENABLE_N, LOW);
    delay(100);  // The sensor needs a moment to start.
  }
  useI2cBus(I2C_SDA, I2C_SCL, I2C_FREQUENCY_HZ);
  Serial.printf("I2C running at %u Hz\n", Wire.getClock());
}

void loopContinuous() {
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

// ----

constexpr bool HAS_CO2_SENSOR = CO2_SDA >= 0;

void setup() {
  Serial.begin(115200);
  const bool powerUp = esp_reset_reason() != ESP_RST_DEEPSLEEP;
  if (powerUp) Serial.println("\nAir quality monitor starting");

  if (USB_POWER_N >= 0) pinMode(USB_POWER_N, INPUT);
  startLight(HAS_CO2_SENSOR && wokenByButton());

  if (EPD_SCK >= 0) SPI.begin(EPD_SCK, -1, EPD_SDI, EPD_CS);
  // 115200 turns on GxEPD2's diagnostics, including "Busy Timeout!". After
  // sleep the display still has its picture, so it needn't start from white.
  display.init(115200, powerUp || !HAS_CO2_SENSOR, 10, false);
  display.setRotation(0);

  sensor.begin(Wire, SEN63C_I2C_ADDR_6B);
  if (HAS_CO2_SENSOR) {
    setUpSchedule(powerUp);
  } else {
    setUpContinuous();
  }
}

void loop() {
  if (HAS_CO2_SENSOR) {
    loopSchedule();
  } else {
    loopContinuous();
  }
}
