// The screen for the 4.2" display, 400x300 pixels, behind the round opening of
// Disc v3. Only a circle of about 290 pixels is visible.
#ifdef ROUND_SCREEN

#include "screen.h"

#include <math.h>

#include "drawing.h"
#include "fonts/BodoniModa15.h"
#include "fonts/BodoniModa19.h"
#include "fonts/BodoniModa27.h"
#include "fonts/BodoniModa74.h"
#include "fonts/BodoniModa88.h"
#include "fonts/Jost10.h"
#include "fonts/Jost13.h"

namespace {

// The middle of the opening. The display sits 0.5 mm (2 pixels) high in the
// case, to keep its lower corners inside the disc.
constexpr int16_t CENTER_X = 200;
constexpr int16_t CENTER_Y = 152;
constexpr int16_t RADIUS = 138;  // Leaves 7 pixels for assembly tolerance.

constexpr int16_t row(int16_t offset) { return CENTER_Y + offset; }

void drawRing(Adafruit_GFX& gfx, int16_t radius, int16_t thickness) {
  for (int16_t y = -radius; y <= radius; y++) {
    for (int16_t x = -radius; x <= radius; x++) {
      const float distance = hypotf(x, y);
      if (distance < radius - 0.3f && distance > radius - 0.3f - thickness) {
        gfx.drawPixel(CENTER_X + x, CENTER_Y + y, ink);
      }
    }
  }
}

// The battery sits in a gap in the bottom of the rings. When it needs charging,
// a black plaque above the gap asks for it.
void drawBattery(Adafruit_GFX& gfx, const Battery& battery) {
  constexpr int16_t MIDDLE = row(RADIUS - 3);  // Between the two rings.
  constexpr int16_t WIDTH = 17, HEIGHT = 9;
  const auto clearRings = [&](int16_t width) {
    gfx.fillRect(CENTER_X - width / 2, MIDDLE - 6, width, 12, paper);
  };

  switch (battery.state) {
    case BatteryState::None:
    case BatteryState::Empty:  // Has its own screen.
      return;
    case BatteryState::UsbPower:
      clearRings(19);
      drawBolt(gfx, CENTER_X - 3, MIDDLE - 4);
      return;
    case BatteryState::Normal:
      clearRings(31);
      drawGauge(gfx, CENTER_X - WIDTH / 2 - 1, MIDDLE - HEIGHT / 2, WIDTH,
                HEIGHT, 1, battery.percent, ink);
      return;
    case BatteryState::Low:
    case BatteryState::Critical: {
      constexpr int16_t GAP = 6, PADDING = 8, PLAQUE_HEIGHT = 15;
      const char* text =
          battery.state == BatteryState::Low ? "CHARGE SOON" : "CHARGE NOW";
      const int16_t content =
          WIDTH + 2 + GAP + measure(gfx, Jost10, text).width;
      const int16_t width = content + 2 * PADDING;
      const int16_t left = CENTER_X - width / 2;
      const int16_t top = row(99);
      gfx.fillRect(left, top, width, PLAQUE_HEIGHT, ink);
      drawGauge(gfx, left + PADDING, top + 3, WIDTH, HEIGHT, 1, battery.percent,
                paper);
      gfx.setTextColor(paper);
      drawText(gfx, Jost10, text, left + PADDING + WIDTH + 2 + GAP, top + 11);
      gfx.setTextColor(ink);
      return;
    }
  }
}

void startScreen(Adafruit_GFX& gfx, const Battery& battery) {
  // White on black stands out across a room and hides no readings.
  const bool inverted = battery.state == BatteryState::Critical;
  ink = inverted ? WHITE : BLACK;
  paper = inverted ? BLACK : WHITE;

  gfx.fillScreen(paper);
  gfx.setTextColor(ink);
  gfx.setTextSize(1);
  gfx.setTextWrap(false);
  drawRing(gfx, RADIUS, 2);
  drawRing(gfx, RADIUS - 5, 1);
  drawBattery(gfx, battery);
}

void drawCo2(Adafruit_GFX& gfx, int16_t co2) {
  const int16_t labelWidth = measure(gfx, Jost13, "CO").width;
  const int16_t subscriptWidth = measure(gfx, Jost10, "2").width;
  const int16_t x = CENTER_X - (labelWidth + 2 + subscriptWidth) / 2;
  drawText(gfx, Jost13, "CO", x, row(-101));
  drawText(gfx, Jost10, "2", x + labelWidth + 2, row(-98));

  const Value value = makeValue(co2 != UNKNOWN_INT16, co2, 0);
  if (value.known()) {
    const bool fits = measure(gfx, BodoniModa88, value.text).width <= 194;
    drawCentered(gfx, fits ? BodoniModa88 : BodoniModa74, value.text, CENTER_X,
                 row(-25));
  } else {
    drawUnknown(gfx, CENTER_X, row(-54), 30);
  }
  drawCentered(gfx, Jost10, "PARTS PER MILLION", CENTER_X, row(-8));
}

void drawTemperature(Adafruit_GFX& gfx, int16_t raw, int16_t center) {
  const Value value = makeValue(raw != UNKNOWN_INT16, raw / 200.0f, 1);
  if (value.known()) {
    constexpr int16_t RING = 2, GAP = 2;
    const int16_t width = measure(gfx, BodoniModa27, value.text).width;
    const int16_t x = center - (width + GAP + 2 * RING + 1) / 2;
    drawText(gfx, BodoniModa27, value.text, x, row(33));
    gfx.drawCircle(x + width + GAP + RING, row(17), RING, ink);
  } else {
    drawUnknown(gfx, center, row(24), 10);
  }
  drawCentered(gfx, Jost10, "CELSIUS", center, row(47));
}

void drawHumidity(Adafruit_GFX& gfx, int16_t raw, int16_t center) {
  const Value value = makeValue(raw != UNKNOWN_INT16, raw / 100.0f, 0);
  if (value.known()) {
    constexpr int16_t GAP = 3;
    const int16_t width = measure(gfx, BodoniModa27, value.text).width;
    const int16_t signWidth = measure(gfx, Jost13, "%").width;
    const int16_t x = center - (width + GAP + signWidth) / 2;
    drawText(gfx, BodoniModa27, value.text, x, row(33));
    drawText(gfx, Jost13, "%", x + width + GAP, row(33));
  } else {
    drawUnknown(gfx, center, row(24), 10);
  }
  drawCentered(gfx, Jost10, "HUMIDITY", center, row(47));
}

void drawPmRow(Adafruit_GFX& gfx, const Readings& readings) {
  const struct {
    const char* label;
    Value value;
    int16_t offset;
  } columns[] = {
      {"PM1", pmValue(readings.pm1), -72},
      {"PM2.5", pmValue(readings.pm2_5), -24},
      {"PM4", pmValue(readings.pm4), 24},
      {"PM10", pmValue(readings.pm10), 72},
  };

  // If one value needs the smaller font, use it for all so the row matches.
  const GFXfont* font = &BodoniModa19;
  for (const auto& column : columns) {
    if (measure(gfx, *font, column.value.text).width > 40) font = &BodoniModa15;
  }

  for (const auto& column : columns) {
    const int16_t center = CENTER_X + column.offset;
    if (column.value.known()) {
      drawCentered(gfx, *font, column.value.text, center, row(76));
    } else {
      drawUnknown(gfx, center, row(70), 8);
    }
    drawCentered(gfx, Jost10, column.label, center, row(90));
  }
}

}  // namespace

void drawReadings(Adafruit_GFX& gfx, const Readings& readings,
                  const Battery& battery) {
  startScreen(gfx, battery);
  drawCo2(gfx, readings.co2);
  drawOrnament(gfx, CENTER_X, row(3), 112);

  drawTemperature(gfx, readings.temperature, CENTER_X - 52);
  gfx.drawFastVLine(CENTER_X, row(15), 33, ink);
  drawHumidity(gfx, readings.humidity, CENTER_X + 52);
  gfx.drawFastHLine(CENTER_X - 100, row(55), 201, ink);

  drawPmRow(gfx, readings);
}

void drawSensorError(Adafruit_GFX& gfx, const Battery& battery) {
  startScreen(gfx, battery);
  drawCentered(gfx, Jost13, "NO SENSOR", CENTER_X, row(-14));
  drawOrnament(gfx, CENTER_X, row(0), 90);
  drawCentered(gfx, Jost10, "CHECK THE WIRING", CENTER_X, row(20));
}

void drawBatteryEmpty(Adafruit_GFX& gfx) {
  startScreen(gfx, {BatteryState::Empty, 0});
  drawGauge(gfx, CENTER_X - 40, row(-72), 74, 38, 2, 0, ink);
  drawCentered(gfx, Jost13, "BATTERY EMPTY", CENTER_X, row(-2));
  drawOrnament(gfx, CENTER_X, row(12), 90);
  drawCentered(gfx, Jost10, "READINGS HAVE STOPPED", CENTER_X, row(32));
  drawCentered(gfx, Jost10, "PLUG IN USB-C", CENTER_X, row(50));
}

#endif
