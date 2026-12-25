// Shows Sensirion SEN63C air quality readings on a Good Display GDEY0154D67
// e-paper panel (1.54", 200x200, SSD1681) driven by a Good Display ESP32-L.

#include <Arduino.h>
#include <Fonts/FreeSansBold12pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <GxEPD2_BW.h>
#include <SensirionI2cSen63c.h>
#include <Wire.h>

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

constexpr uint32_t READ_INTERVAL_MS = 5000;
constexpr uint32_t DRAW_INTERVAL_MS = 30000;
// Partial refreshes don't flicker but leave ghosting, so clear it regularly.
constexpr int DRAWS_PER_FULL_REFRESH = 10;

// Raw values the SEN63C returns while a reading is unknown. CO2 stays unknown
// for up to 24 s after the measurement starts.
constexpr uint16_t UNKNOWN_PM = 0xFFFF;
constexpr int16_t UNKNOWN_INT16 = 0x7FFF;

struct Readings {
  uint16_t pm1, pm2_5, pm4, pm10;  // ug/m3 x 10
  int16_t humidity;                // % x 100
  int16_t temperature;             // C x 200
  int16_t co2;                     // ppm
};

GxEPD2_BW<GxEPD2_154_GDEY0154D67, GxEPD2_154_GDEY0154D67::HEIGHT> display(
    GxEPD2_154_GDEY0154D67(EPD_CS, EPD_DC, EPD_RES, EPD_BUSY));
SensirionI2cSen63c sensor;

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

void printLeft(const String& text, int16_t baseline) {
  display.setCursor(6, baseline);
  display.print(text);
}

void printRight(const String& text, int16_t baseline) {
  int16_t left, top;
  uint16_t width, height;
  display.getTextBounds(text, 0, 0, &left, &top, &width, &height);
  display.setCursor(display.width() - 6 - width - left, baseline);
  display.print(text);
}

// Draws one screen, using a full refresh every DRAWS_PER_FULL_REFRESH draws.
template <typename DrawContent>
void refreshDisplay(DrawContent drawContent) {
  static int drawCount = 0;
  if (drawCount++ % DRAWS_PER_FULL_REFRESH == 0) {
    display.setFullWindow();
  } else {
    display.setPartialWindow(0, 0, display.width(), display.height());
  }

  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    drawContent();
  } while (display.nextPage());
  display.powerOff();
}

void drawReadings(const Readings& r) {
  refreshDisplay([&r] {
    display.setFont(&FreeSansBold12pt7b);
    printLeft("CO2", 26);
    display.setFont(&FreeSansBold9pt7b);
    printLeft("ppm", 46);
    display.setFont(&FreeSansBold24pt7b);
    printRight(formatCo2(r.co2), 46);
    display.fillRect(6, 58, display.width() - 12, 2, GxEPD_BLACK);

    const struct {
      const char* label;
      String value;
    } rows[] = {
        {"Temp", formatScaled(r.temperature, 200) + " C"},
        {"Humidity", formatScaled(r.humidity, 100) + " %"},
        {"PM1", formatPm(r.pm1) + " ug/m3"},
        {"PM2.5", formatPm(r.pm2_5) + " ug/m3"},
        {"PM4", formatPm(r.pm4) + " ug/m3"},
        {"PM10", formatPm(r.pm10) + " ug/m3"},
    };
    display.setFont(&FreeSansBold9pt7b);
    int16_t baseline = 82;
    for (const auto& row : rows) {
      printLeft(row.label, baseline);
      printRight(row.value, baseline);
      baseline += 22;
    }
  });
}

void drawSensorError() {
  refreshDisplay([] {
    display.setFont(&FreeSansBold12pt7b);
    printLeft("No SEN63C", 90);
    display.setFont(&FreeSansBold9pt7b);
    printLeft("Check the wiring", 118);
  });
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nAir quality monitor starting");

  // 115200 turns on GxEPD2's diagnostics, including "Busy Timeout!".
  display.init(115200, true, 10, false);
  display.setRotation(0);
  display.setTextColor(GxEPD_BLACK);
  display.setTextWrap(false);

  Wire.begin(I2C_SDA, I2C_SCL, I2C_FREQUENCY_HZ);
  Serial.printf("I2C running at %u Hz\n", Wire.getClock());
  sensor.begin(Wire, SEN63C_I2C_ADDR_6B);
}

void loop() {
  static bool errorShown = false;
  static bool readingsShown = false;
  static bool co2Shown = false;
  static uint32_t lastDraw = 0;

  Readings readings;
  if (!sensorRunning) {
    sensorRunning = startSensor();
    delay(1100);  // The first reading is ready after about a second.
  }
  if (sensorRunning) sensorRunning = readSensor(readings);

  if (!sensorRunning) {
    if (!errorShown) drawSensorError();
    errorShown = true;
    readingsShown = false;
  } else {
    logReadings(readings);
    const bool co2Known = readings.co2 != UNKNOWN_INT16;
    // Draw early when CO2 first arrives instead of showing "--" for 30 s.
    if (!readingsShown || (co2Known && !co2Shown) ||
        millis() - lastDraw >= DRAW_INTERVAL_MS) {
      drawReadings(readings);
      lastDraw = millis();
      readingsShown = true;
      co2Shown = co2Known;
    }
    errorShown = false;
  }

  delay(READ_INTERVAL_MS);
}
