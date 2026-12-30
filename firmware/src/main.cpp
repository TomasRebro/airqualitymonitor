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
#include "dandelion.h"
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

// How long the start-up animation plays: as long as the first readings take.
// Measuring now and then, that's one CO2 measurement and then the particulate
// matter. Measuring all the time, CO2 comes last, after 24 seconds or sooner.
constexpr uint32_t SCHEDULE_START_UP_MS =
    CO2_MEASUREMENT_MS + PARTICLE_START_UP_MS + (PARTICLE_SAMPLES - 1) * 1000;
constexpr uint32_t CONTINUOUS_START_UP_MS = 24000;
// The ESP32-L shows what it has after this long.
constexpr uint32_t MAX_START_UP_MS = 40000;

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

// Leaves the display's power on after a partial refresh.
template <typename DrawContent>
void drawPicture(DrawContent drawContent, bool fullRefresh) {
  if (fullRefresh) {
    display.setFullWindow();
  } else {
    display.setPartialWindow(0, 0, display.width(), display.height());
  }

  display.firstPage();
  do {
    drawContent();
  } while (display.nextPage());
}

// Draws one screen, using a full refresh every DRAWS_PER_FULL_REFRESH draws or
// when asked to.
template <typename DrawContent>
void refreshDisplay(DrawContent drawContent, bool fullRefresh = false) {
  if (fullRefresh) drawCount = 0;
  drawPicture(drawContent, drawCount++ % DRAWS_PER_FULL_REFRESH == 0);
  display.powerOff();
}

// After power-up there are no readings to show yet, so the start-up animation
// plays until the first ones are complete.
struct {
  bool active = false;
  bool thanks = false;  // After turning on, not after changing the battery.
  Battery battery;
  uint32_t start, duration;
  uint32_t pictureMs;  // What the last picture took. 0 before the first one.
} startUp;

// Draws the start-up animation as it is now, and returns how long to wait before
// the next picture. Keeping the display's power on makes the pictures quicker,
// so finish with refreshDisplay(), using a full refresh to clear the ghosting.
uint32_t drawStartUp() {
  const bool first = startUp.pictureMs == 0;
  const uint32_t start = millis(), time = start - startUp.start;
  drawPicture(
      [&] {
        drawStartingUp(display, time, startUp.duration, startUp.battery,
                       startUp.thanks);
      },
      first);
  const uint32_t took = millis() - start;
  // The first one is a full refresh, much slower than those that follow.
  startUp.pictureMs = first ? 500 : max<uint32_t>(took, 1);
  if (!isDandelionCalm(time, startUp.duration) || took >= 1000) return 0;
  return 1000 - took;
}

void beginStartUp(const Battery& battery, uint32_t duration) {
  startUp.active = true;
  startUp.battery = battery;
  startUp.start = millis();
  startUp.duration = duration;
  startUp.pictureMs = 0;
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
constexpr Schedule FIRST_SCHEDULE = {
    {UNKNOWN_PM, UNKNOWN_PM, UNKNOWN_PM, UNKNOWN_PM, UNKNOWN_INT16,
     UNKNOWN_INT16, UNKNOWN_INT16},
    0, 0, BatteryState::None};
RTC_DATA_ATTR Schedule schedule = FIRST_SCHEDULE;

// The board has no power switch: turned off means asleep until someone holds
// the button or plugs in USB. drawTurnedOff() mentions this time too.
constexpr uint32_t TURN_ON_HOLD_MS = 3000;
RTC_DATA_ATTR bool turnedOff = false;

// Seconds since power-up. Unlike millis(), this goes on during deep sleep.
uint32_t now() {
  timeval time;
  gettimeofday(&time, nullptr);
  return time.tv_sec;
}

void useParticleBus() { useI2cBus(I2C_SDA, I2C_SCL, I2C_FREQUENCY_HZ); }

// Waits while a sensor works. After power-up the start-up animation plays
// meanwhile, but only pictures that are ready in time: it mustn't hold up the
// readings.
void waitForSensor(uint32_t ms) {
  const uint32_t start = millis();
  const auto left = [&]() -> uint32_t {
    const uint32_t passed = millis() - start;
    return passed < ms ? ms - passed : 0;
  };
  while (startUp.active && left() >= startUp.pictureMs) {
    const uint32_t pause = drawStartUp();
    waitAsleep(min(left(), pause));
  }
  waitAsleep(left());
}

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
    if (i > 0) waitForSensor(1000);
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
    waitForSensor(CO2_MEASUREMENT_MS);
    readCo2Measurement(reading);
  }
  r.co2 = reading.co2;
  r.temperature = reading.temperature;
  r.humidity = reading.humidity;
}

void drawSchedule(const Battery& battery) {
  const Readings& r = schedule.readings;
  // The flicker of a full refresh also draws the eye to a battery warning.
  const bool fullRefresh =
      startUp.active || battery.state != schedule.batteryShown;
  startUp.active = false;
  if (r.co2 == UNKNOWN_INT16 && r.pm2_5 == UNKNOWN_PM) {
    refreshDisplay([&] { drawSensorError(display, battery); }, fullRefresh);
  } else {
    refreshDisplay([&] { drawReadings(display, r, battery); }, fullRefresh);
  }
  schedule.batteryShown = battery.state;
}

void setUpSchedule(bool powerUp) {
  powerSensor(false);
  if (!powerUp) return;
  const Battery battery = readBattery();
  if (battery.state == BatteryState::Empty) stopUntilCharged();
  setUpCo2Sensor();
  beginStartUp(battery, SCHEDULE_START_UP_MS);
  readCo2(schedule.readings);  // The first one after power-up is less accurate.
}

// Returns false as soon as the button is up.
bool isButtonHeld(uint32_t ms) {
  const uint32_t start = millis();
  while (digitalRead(LIGHT_BUTTON_N) == LOW) {
    if (millis() - start >= ms) return true;
    delay(10);
  }
  return false;
}

// For shipping and storage.
void turnOff() {
  Serial.println("Turning off");
  refreshDisplay([] { drawTurnedOff(display); }, true);
  display.hibernate();
  stopLight();
  turnOffCo2Sensor();
  turnedOff = true;
  while (digitalRead(LIGHT_BUTTON_N) == LOW) delay(10);
  // USB power ends the sleep at once and turns the monitor on. If it's plugged
  // in already, wait until someone unplugs it or holds the button.
  while (onUsbPower() && !isButtonHeld(TURN_ON_HOLD_MS)) delay(50);
  deepSleep(0, true);
}

// Call this after waking up while turned off. Goes back to sleep unless someone
// really wants to turn the monitor on: things may press the button in a parcel.
void turnOn() {
  pinMode(LIGHT_BUTTON_N, INPUT_PULLUP);
  if (!onUsbPower() && !isButtonHeld(TURN_ON_HOLD_MS)) deepSleep(0, true);
  turnedOff = false;
  schedule = FIRST_SCHEDULE;
  batteryTracker = BatteryTracker();
  startUp.thanks = true;
}

void loopSchedule() {
  if (isTurnOffAsked()) turnOff();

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
      const uint32_t passed = millis() - start;
      if (particles && passed < PARTICLE_START_UP_MS) {
        waitForSensor(PARTICLE_START_UP_MS - passed);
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
    const uint32_t start = millis();
    while (millis() - start < READ_INTERVAL_MS && !isTurnOffAsked()) delay(50);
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

bool complete(const Readings& r) {
  return r.co2 != UNKNOWN_INT16 && r.temperature != UNKNOWN_INT16 &&
         r.humidity != UNKNOWN_INT16 && r.pm1 != UNKNOWN_PM &&
         r.pm2_5 != UNKNOWN_PM && r.pm4 != UNKNOWN_PM && r.pm10 != UNKNOWN_PM;
}

// Plays the start-up animation until the sensor knows every value. Returns
// false if the sensor stops answering.
bool warmUp(Readings& readings, const Battery& battery) {
  // The first reading is ready after about a second.
  constexpr uint32_t FIRST_READING_MS = 1100;
  beginStartUp(battery, CONTINUOUS_START_UP_MS);
  for (;;) {
    delay(drawStartUp());
    const uint32_t passed = millis() - startUp.start;
    if (passed < FIRST_READING_MS) continue;
    if (!readSensor(readings)) return false;
    if (complete(readings) || passed >= MAX_START_UP_MS) return true;
  }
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
  bool fullRefresh = battery.state != batteryShown;

  Readings readings;
  if (sensorRunning) {
    sensorRunning = readSensor(readings);
  } else if (startSensor()) {
    sensorRunning = warmUp(readings, battery);
    startUp.active = false;
    // The animation has replaced whatever was on the screen.
    errorShown = readingsShown = false;
    fullRefresh = true;
  }

  if (!sensorRunning) {
    if (!errorShown || fullRefresh) {
      refreshDisplay([&battery] { drawSensorError(display, battery); },
                     fullRefresh);
      batteryShown = battery.state;
    }
    errorShown = true;
    readingsShown = false;
  } else {
    logReadings(readings);
    const bool co2Known = readings.co2 != UNKNOWN_INT16;
    // Draw early when CO2 first arrives instead of showing "--" for 30 s.
    if (!readingsShown || fullRefresh || (co2Known && !co2Shown) ||
        millis() - lastDraw >= DRAW_INTERVAL_MS) {
      refreshDisplay(
          [&] { drawReadings(display, readings, battery); }, fullRefresh);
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
  bool powerUp = esp_reset_reason() != ESP_RST_DEEPSLEEP;
  if (powerUp) Serial.println("\nAir quality monitor starting");

  if (USB_POWER_N >= 0) pinMode(USB_POWER_N, INPUT);
  if (turnedOff) {
    turnOn();
    powerUp = true;
  }
  const bool byButton = HAS_CO2_SENSOR && wokenByButton();
  // The button that turned the monitor on shouldn't turn it off again.
  startLight(byButton, byButton && !powerUp);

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
