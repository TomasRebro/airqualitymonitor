// The screen for the square 1.54" display, 200x200 pixels.
#ifndef ROUND_SCREEN

#include "screen.h"

#include <math.h>

#include "dandelion.h"
#include "drawing.h"
#include "fonts/BodoniModa15.h"
#include "fonts/BodoniModa19.h"
#include "fonts/BodoniModa27.h"
#include "fonts/BodoniModa52.h"
#include "fonts/BodoniModa62.h"
#include "fonts/Jost10.h"
#include "fonts/Jost13.h"

namespace {

constexpr int16_t SIZE = 200;
constexpr int16_t CENTER = SIZE / 2;

// A rectangular border whose corners are scooped out by a circle.
void drawFrame(Adafruit_GFX& gfx, int16_t inset, int16_t radius,
               int16_t thickness) {
  for (int16_t y = 0; y < CENTER - inset; y++) {
    for (int16_t x = 0; x < CENTER - inset; x++) {
      const float distance = hypotf(x + 0.5f, y + 0.5f);
      const bool inside = distance >= radius;
      const bool nearEdge =
          x < thickness || y < thickness || distance < radius + thickness;
      if (!inside || !nearEdge) continue;

      const int16_t left = inset + x, right = SIZE - 1 - left;
      const int16_t top = inset + y, bottom = SIZE - 1 - top;
      gfx.drawPixel(left, top, ink);
      gfx.drawPixel(right, top, ink);
      gfx.drawPixel(left, bottom, ink);
      gfx.drawPixel(right, bottom, ink);
    }
  }
}

// The battery sits in a gap in the bottom of the frame. When it needs charging
// the gap becomes a black plaque with a request.
void drawBattery(Adafruit_GFX& gfx, const Battery& battery) {
  constexpr int16_t MIDDLE = 194;  // Between the two lines of the frame.
  constexpr int16_t WIDTH = 17, HEIGHT = 9;
  const auto clearFrame = [&](int16_t width) {
    gfx.fillRect(CENTER - width / 2, MIDDLE - 5, width, 11, paper);
  };

  switch (battery.state) {
    case BatteryState::None:
    case BatteryState::Empty:  // Has its own screen.
      return;
    case BatteryState::UsbPower:
      clearFrame(17);
      drawBolt(gfx, CENTER - 3, MIDDLE - 4);
      return;
    case BatteryState::Normal:
      clearFrame(29);
      drawGauge(gfx, CENTER - WIDTH / 2 - 1, MIDDLE - HEIGHT / 2, WIDTH, HEIGHT,
                1, battery.percent, ink);
      return;
    case BatteryState::Low:
    case BatteryState::Critical: {
      constexpr int16_t GAP = 6, PADDING = 7, PLAQUE_HEIGHT = 13;
      const char* text =
          battery.state == BatteryState::Low ? "CHARGE SOON" : "CHARGE NOW";
      const int16_t content =
          WIDTH + 2 + GAP + measure(gfx, Jost10, text).width;
      const int16_t width = content + 2 * PADDING;
      const int16_t left = CENTER - width / 2;
      const int16_t top = SIZE - 1 - PLAQUE_HEIGHT;
      gfx.fillRect(left, top, width, PLAQUE_HEIGHT, ink);
      drawGauge(gfx, left + PADDING, top + 2, WIDTH, HEIGHT, 1, battery.percent,
                paper);
      gfx.setTextColor(paper);
      drawText(gfx, Jost10, text, left + PADDING + WIDTH + 2 + GAP, top + 10);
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
  drawFrame(gfx, 3, 9, 2);
  drawFrame(gfx, 7, 9, 1);
  drawBattery(gfx, battery);
}

void drawCo2(Adafruit_GFX& gfx, int16_t co2) {
  drawCo2Label(gfx, CENTER, 27);

  const Value value = makeValue(co2 != UNKNOWN_INT16, co2, 0);
  if (value.known()) {
    const bool fits = measure(gfx, BodoniModa62, value.text).width <= 166;
    const GFXfont& font = fits ? BodoniModa62 : BodoniModa52;
    drawCentered(gfx, font, value.text, CENTER, 81);
  } else {
    drawUnknown(gfx, CENTER, 59, 22);
  }
  drawCo2Advice(gfx, Jost10, co2, CENTER, 95);
}

void drawTemperature(Adafruit_GFX& gfx, int16_t raw, int16_t center) {
  const Value value = makeValue(raw != UNKNOWN_INT16, raw / 200.0f, 1);
  if (value.known()) {
    constexpr int16_t RING = 2, RING_WIDTH = 2 * RING + 1, GAP = 2;
    const int16_t width = measure(gfx, BodoniModa27, value.text).width;
    const int16_t unitWidth =
        RING_WIDTH + GAP + measure(gfx, Jost13, "C").width;
    const int16_t x = center - (width + GAP + unitWidth) / 2;
    drawText(gfx, BodoniModa27, value.text, x, 129);
    gfx.drawCircle(x + width + GAP + RING, 113, RING, ink);
    drawText(gfx, Jost13, "C", x + width + GAP + RING_WIDTH + GAP, 129);
  } else {
    drawUnknown(gfx, center, 120, 10);
  }
  drawCentered(gfx, Jost10, "TEMPERATURE", center, 142);
}

void drawHumidity(Adafruit_GFX& gfx, int16_t raw, int16_t center) {
  const Value value = makeValue(raw != UNKNOWN_INT16, raw / 100.0f, 0);
  if (value.known()) {
    constexpr int16_t GAP = 3;
    const int16_t width = measure(gfx, BodoniModa27, value.text).width;
    const int16_t signWidth = measure(gfx, Jost13, "%").width;
    const int16_t x = center - (width + GAP + signWidth) / 2;
    drawText(gfx, BodoniModa27, value.text, x, 129);
    drawText(gfx, Jost13, "%", x + width + GAP, 129);
  } else {
    drawUnknown(gfx, center, 120, 10);
  }
  drawCentered(gfx, Jost10, "HUMIDITY", center, 142);
}

void drawPmRow(Adafruit_GFX& gfx, const Readings& readings) {
  const struct {
    const char* label;
    Value value;
    int16_t center;
  } columns[] = {
      {"PM1", pmValue(readings.pm1), 36},
      {"PM2.5", pmValue(readings.pm2_5), 79},
      {"PM4", pmValue(readings.pm4), 121},
      {"PM10", pmValue(readings.pm10), 164},
  };

  // If one value needs the smaller font, use it for all so the row matches.
  const GFXfont* font = &BodoniModa19;
  for (const auto& column : columns) {
    if (measure(gfx, *font, column.value.text).width > 39) font = &BodoniModa15;
  }

  for (const auto& column : columns) {
    if (column.value.known()) {
      drawCentered(gfx, *font, column.value.text, column.center, 169);
    } else {
      drawUnknown(gfx, column.center, 163, 8);
    }
    drawCentered(gfx, Jost10, column.label, column.center, 183);
  }
}

}  // namespace

void drawReadings(Adafruit_GFX& gfx, const Readings& readings,
                  const Battery& battery) {
  startScreen(gfx, battery);
  drawCo2(gfx, readings.co2);
  drawOrnament(gfx, CENTER, 103, 78);

  drawTemperature(gfx, readings.temperature, 58);
  gfx.drawFastVLine(CENTER, 112, 30, ink);
  drawHumidity(gfx, readings.humidity, 143);
  gfx.drawFastHLine(22, 149, 157, ink);

  drawPmRow(gfx, readings);
}

void drawStartingUp(Adafruit_GFX& gfx, uint32_t time, uint32_t duration,
                    const Battery& battery, bool thanks) {
  startScreen(gfx, battery);
  // The line stays where it is when the readings replace the flower.
  drawDandelion(gfx, CENTER, 103, 78, time, duration);
  drawStartUpText(gfx, CENTER, 137, time, thanks);
}

void drawSensorError(Adafruit_GFX& gfx, const Battery& battery) {
  startScreen(gfx, battery);
  drawCentered(gfx, Jost13, "NO SENSOR", CENTER, 88);
  drawOrnament(gfx, CENTER, 101, 78);
  drawCentered(gfx, Jost10, "CHECK THE WIRING", CENTER, 119);
}

void drawTurnedOff(Adafruit_GFX& gfx) {
  startScreen(gfx, {BatteryState::None, 0});
  // The button is in the top edge of the case, above the arrow.
  drawUpArrow(gfx, CENTER, 15, 16);
  drawPlaque(gfx, Jost13, "TO TURN ON", CENTER, 50);
  drawCentered(gfx, Jost10, "HOLD THE TOP BUTTON", CENTER, 69);
  drawCentered(gfx, Jost10, "FOR 3 SECONDS", CENTER, 82);
  drawCentered(gfx, Jost10, "OR PLUG IN USB-C", CENTER, 96);
  drawOrnament(gfx, CENTER, 105, 78);

  // Night under the line. A flower grows over it when the monitor starts.
  constexpr int16_t EDGE = 11, CORNER = 13;  // The corners follow the frame.
  for (int16_t y = 112; y < SIZE - EDGE; y++) {
    const int16_t up = SIZE - 1 - 7 - y;
    const int16_t left =
        up < CORNER ? max<int16_t>(EDGE, 7 + sqrtf(CORNER * CORNER - up * up))
                    : EDGE;
    gfx.drawFastHLine(left, y, SIZE - 2 * left, ink);
  }
  drawMoon(gfx, CENTER, 141, 18, paper);
  drawStar(gfx, CENTER + 8, 135, 4, paper);
  drawStar(gfx, CENTER - 50, 128, 5, paper);
  drawStar(gfx, CENTER + 48, 149, 5, paper);
  drawStar(gfx, CENTER - 36, 153, 2, paper);
  drawStar(gfx, CENTER + 64, 125, 2, paper);
  drawStar(gfx, CENTER - 70, 150, 2, paper);
  gfx.setTextColor(paper);
  drawCentered(gfx, Jost13, "ASLEEP", CENTER, 178);
  gfx.setTextColor(ink);
}

void drawBatteryEmpty(Adafruit_GFX& gfx) {
  startScreen(gfx, {BatteryState::Empty, 0});
  drawGauge(gfx, CENTER - 29, 42, 54, 28, 2, 0, ink);
  drawCentered(gfx, Jost13, "BATTERY EMPTY", CENTER, 102);
  drawOrnament(gfx, CENTER, 115, 78);
  drawCentered(gfx, Jost10, "READINGS HAVE STOPPED", CENTER, 133);
  drawCentered(gfx, Jost10, "PLUG IN USB-C", CENTER, 149);
}

#endif
