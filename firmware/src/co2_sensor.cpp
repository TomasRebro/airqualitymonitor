#include "co2_sensor.h"

#include "config.h"
#include "i2c_bus.h"

namespace {

// Commands and timings are from the SCD4x datasheet, version 1.5.
constexpr uint8_t ADDRESS = 0x62;
constexpr uint16_t STOP_PERIODIC_MEASUREMENT = 0x3F86;
constexpr uint16_t SET_TEMPERATURE_OFFSET = 0x241D;
constexpr uint16_t MEASURE_SINGLE_SHOT = 0x219D;
constexpr uint16_t READ_MEASUREMENT = 0xEC05;
constexpr uint16_t POWER_DOWN = 0x36E0;
constexpr uint16_t WAKE_UP = 0x36F6;

// How much the sensor's own warmth raises its temperature, in C. The factory's
// 4 C is for constant measuring; one measurement every 5 minutes hardly warms
// it. Compare with a good thermometer once the case is built. It also corrects
// the humidity, but doesn't affect CO2.
constexpr float TEMPERATURE_OFFSET = 0.0f;

uint8_t checksum(uint16_t word) {
  uint8_t crc = 0xFF;
  for (uint8_t byte : {uint8_t(word >> 8), uint8_t(word)}) {
    crc ^= byte;
    for (int bit = 0; bit < 8; bit++) {
      crc = crc & 0x80 ? crc << 1 ^ 0x31 : crc << 1;
    }
  }
  return crc;
}

void write(uint16_t word) {
  Wire.write(uint8_t(word >> 8));
  Wire.write(uint8_t(word));
}

bool finish(const char* action) {
  const uint8_t error = Wire.endTransmission();
  if (error != 0) Serial.printf("SCD41 %s failed: error %u\n", action, error);
  return error == 0;
}

void useCo2Bus() { useI2cBus(CO2_SDA, CO2_SCL, I2C_FREQUENCY_HZ); }

}  // namespace

bool setUpCo2Sensor() {
  useCo2Bus();
  // It may be turned off. It never confirms this command.
  Wire.beginTransmission(ADDRESS);
  write(WAKE_UP);
  Wire.endTransmission();
  delay(30);

  // It keeps its power when only the ESP32 restarts, so it may be busy.
  Wire.beginTransmission(ADDRESS);
  write(STOP_PERIODIC_MEASUREMENT);
  Wire.endTransmission();
  delay(500);

  const uint16_t offset = lroundf(TEMPERATURE_OFFSET * 65535 / 175);
  Wire.beginTransmission(ADDRESS);
  write(SET_TEMPERATURE_OFFSET);
  write(offset);
  Wire.write(checksum(offset));
  if (!finish("setup")) return false;
  delay(1);
  return true;
}

void turnOffCo2Sensor() {
  useCo2Bus();
  Wire.beginTransmission(ADDRESS);
  write(POWER_DOWN);
  finish("power down");
  delay(1);
}

bool startCo2Measurement() {
  useCo2Bus();
  Wire.beginTransmission(ADDRESS);
  write(MEASURE_SINGLE_SHOT);
  return finish("start");
}

bool readCo2Measurement(Co2Reading& reading) {
  useCo2Bus();
  Wire.beginTransmission(ADDRESS);
  write(READ_MEASUREMENT);
  if (!finish("read")) return false;
  delay(1);

  uint16_t words[3];
  constexpr size_t LENGTH = 9;  // Each word is followed by its checksum.
  if (Wire.requestFrom(ADDRESS, LENGTH) != LENGTH) {
    Serial.println("SCD41 read failed: no data");
    return false;
  }
  for (uint16_t& word : words) {
    word = Wire.read() << 8;
    word |= Wire.read();
    if (Wire.read() != checksum(word)) {
      Serial.println("SCD41 read failed: wrong checksum");
      return false;
    }
  }
  if (words[0] == 0) return false;  // 0 ppm: the measurement didn't finish.

  reading.co2 = min<uint16_t>(words[0], INT16_MAX - 1);
  reading.temperature = lroundf((-45 + 175 * words[1] / 65535.0f) * 200);
  reading.humidity = lroundf(100 * words[2] / 65535.0f * 100);
  return true;
}
