#include "screen.h"

#include <math.h>
#include <stdio.h>

#include "fonts/BodoniModa15.h"
#include "fonts/BodoniModa19.h"
#include "fonts/BodoniModa27.h"
#include "fonts/BodoniModa52.h"
#include "fonts/BodoniModa62.h"
#include "fonts/Jost13.h"
#include "fonts/Jost10.h"

namespace {

constexpr uint16_t BLACK = 0x0000;
constexpr uint16_t WHITE = 0xFFFF;
// startScreen() swaps these when the battery is critical.
uint16_t ink = BLACK;
uint16_t paper = WHITE;

constexpr int16_t SIZE = 200;
constexpr int16_t CENTER = SIZE / 2;

// A measured value as text. Empty while the sensor doesn't know it yet.
struct Value {
  char text[12] = "";
  bool known() const { return text[0] != '\0'; }
};

Value makeValue(bool known, float number, int decimals) {
  Value value;
  if (known) {
    // Three digits or more leave no room for decimals.
    if (fabsf(number) >= 99.95f) decimals = 0;
    snprintf(value.text, sizeof(value.text), "%.*f", decimals, number);
  }
  return value;
}

Value pmValue(uint16_t raw) {
  return makeValue(raw != UNKNOWN_PM, raw / 10.0f, 1);
}

struct Extent {
  int16_t left;  // offset of the first inked pixel from the cursor
  int16_t width;
};

Extent measure(Adafruit_GFX& gfx, const GFXfont& font, const char* text) {
  int16_t left, top;
  uint16_t width, height;
  gfx.setFont(&font);
  gfx.getTextBounds(text, 0, 0, &left, &top, &width, &height);
  return {left, static_cast<int16_t>(width)};
}

// Draws text whose first inked pixel is at x.
void drawText(Adafruit_GFX& gfx, const GFXfont& font, const char* text,
              int16_t x, int16_t baseline) {
  const Extent extent = measure(gfx, font, text);
  gfx.setCursor(x - extent.left, baseline);
  gfx.print(text);
}

void drawCentered(Adafruit_GFX& gfx, const GFXfont& font, const char* text,
                  int16_t center, int16_t baseline) {
  const int16_t width = measure(gfx, font, text).width;
  drawText(gfx, font, text, center - width / 2, baseline);
}

void drawUnknown(Adafruit_GFX& gfx, int16_t center, int16_t y, int16_t width) {
  gfx.fillRect(center - width / 2, y, width, width > 12 ? 2 : 1, ink);
}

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

// A horizontal line with a small diamond in the middle.
void drawOrnament(Adafruit_GFX& gfx, int16_t y) {
  constexpr int16_t HALF_WIDTH = 78, GAP = 7, DIAMOND = 3;
  gfx.drawFastHLine(CENTER - HALF_WIDTH, y, HALF_WIDTH - GAP, ink);
  gfx.drawFastHLine(CENTER + GAP + 1, y, HALF_WIDTH - GAP, ink);
  for (int16_t row = -DIAMOND; row <= DIAMOND; row++) {
    const int16_t half = DIAMOND - abs(row);
    gfx.drawFastHLine(CENTER - half, y + row, 2 * half + 1, ink);
  }
}

// A battery outline of the given size, filled from the left.
void drawGauge(Adafruit_GFX& gfx, int16_t x, int16_t y, int16_t width,
               int16_t height, int16_t border, int percent, uint16_t color) {
  const int16_t inset = border + 1;
  const int16_t fill = ((width - 2 * inset) * percent + 50) / 100;
  for (int16_t i = 0; i < border; i++) {
    gfx.drawRect(x + i, y + i, width - 2 * i, height - 2 * i, color);
  }
  gfx.fillRect(x + width, y + height / 3, border + 1, height - height / 3 * 2,
               color);
  gfx.fillRect(x + inset, y + inset, fill, height - 2 * inset, color);
}

void drawBolt(Adafruit_GFX& gfx, int16_t x, int16_t y) {
  static const uint8_t BOLT[] PROGMEM = {0x08, 0x18, 0x30, 0x70, 0xFE, 0x1C,
                                         0x18, 0x30, 0x20};
  gfx.drawBitmap(x, y, BOLT, 7, 9, ink);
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
  const int16_t labelWidth = measure(gfx, Jost13, "CO").width;
  const int16_t subscriptWidth = measure(gfx, Jost10, "2").width;
  const int16_t x = CENTER - (labelWidth + 2 + subscriptWidth) / 2;
  drawText(gfx, Jost13, "CO", x, 27);
  drawText(gfx, Jost10, "2", x + labelWidth + 2, 30);

  const Value value = makeValue(co2 != UNKNOWN_INT16, co2, 0);
  if (value.known()) {
    const bool fits = measure(gfx, BodoniModa62, value.text).width <= 166;
    const GFXfont& font = fits ? BodoniModa62 : BodoniModa52;
    drawCentered(gfx, font, value.text, CENTER, 81);
  } else {
    drawUnknown(gfx, CENTER, 59, 22);
  }
  drawCentered(gfx, Jost10, "PARTS PER MILLION", CENTER, 95);
}

void drawTemperature(Adafruit_GFX& gfx, int16_t raw, int16_t center) {
  const Value value = makeValue(raw != UNKNOWN_INT16, raw / 200.0f, 1);
  if (value.known()) {
    constexpr int16_t RING = 2, GAP = 2;
    const int16_t width = measure(gfx, BodoniModa27, value.text).width;
    const int16_t x = center - (width + GAP + 2 * RING + 1) / 2;
    drawText(gfx, BodoniModa27, value.text, x, 129);
    gfx.drawCircle(x + width + GAP + RING, 113, RING, ink);
  } else {
    drawUnknown(gfx, center, 120, 10);
  }
  drawCentered(gfx, Jost10, "CELSIUS", center, 142);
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
  drawOrnament(gfx, 103);

  drawTemperature(gfx, readings.temperature, 58);
  gfx.drawFastVLine(CENTER, 112, 30, ink);
  drawHumidity(gfx, readings.humidity, 143);
  gfx.drawFastHLine(22, 149, 157, ink);

  drawPmRow(gfx, readings);
}

void drawSensorError(Adafruit_GFX& gfx, const Battery& battery) {
  startScreen(gfx, battery);
  drawCentered(gfx, Jost13, "NO SENSOR", CENTER, 88);
  drawOrnament(gfx, 101);
  drawCentered(gfx, Jost10, "CHECK THE WIRING", CENTER, 119);
}

void drawBatteryEmpty(Adafruit_GFX& gfx) {
  startScreen(gfx, {BatteryState::Empty, 0});
  drawGauge(gfx, CENTER - 29, 42, 54, 28, 2, 0, ink);
  drawCentered(gfx, Jost13, "BATTERY EMPTY", CENTER, 102);
  drawOrnament(gfx, 115);
  drawCentered(gfx, Jost10, "READINGS HAVE STOPPED", CENTER, 133);
  drawCentered(gfx, Jost10, "PLUG IN USB-C", CENTER, 149);
}
