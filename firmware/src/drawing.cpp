#include "drawing.h"

#include <math.h>
#include <stdio.h>

#include "fonts/Jost10.h"
#include "fonts/Jost13.h"

namespace {

// In ppm. The German Environment Agency calls CO2 elevated from 1000 and
// unacceptable above 2000. An occupied room often passes 1000, so the advice
// starts a little later.
constexpr int16_t CO2_ELEVATED = 1200;
constexpr int16_t CO2_HIGH = 2000;

}  // namespace

uint16_t ink = BLACK;
uint16_t paper = WHITE;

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

Extent measure(Adafruit_GFX& gfx, const GFXfont& font, const char* text) {
  int16_t left, top;
  uint16_t width, height;
  gfx.setFont(&font);
  gfx.getTextBounds(text, 0, 0, &left, &top, &width, &height);
  return {left, static_cast<int16_t>(width)};
}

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

void drawCo2Label(Adafruit_GFX& gfx, int16_t center, int16_t baseline) {
  constexpr int16_t SUBSCRIPT_GAP = 2, UNIT_GAP = 6;
  const int16_t co = measure(gfx, Jost13, "CO").width + SUBSCRIPT_GAP;
  const int16_t two = measure(gfx, Jost10, "2").width + UNIT_GAP;
  const int16_t x = center - (co + two + measure(gfx, Jost13, "PPM").width) / 2;
  drawText(gfx, Jost13, "CO", x, baseline);
  drawText(gfx, Jost10, "2", x + co, baseline + 3);
  drawText(gfx, Jost13, "PPM", x + co + two, baseline);
}

void drawPlaque(Adafruit_GFX& gfx, const GFXfont& font, const char* text,
                int16_t center, int16_t baseline) {
  constexpr int16_t PADDING_X = 8, PADDING_Y = 3;
  int16_t left, top;
  uint16_t width, height;
  gfx.setFont(&font);
  gfx.getTextBounds(text, 0, baseline, &left, &top, &width, &height);
  gfx.fillRect(center - width / 2 - PADDING_X, top - PADDING_Y,
               width + 2 * PADDING_X, height + 2 * PADDING_Y, ink);
  gfx.setTextColor(paper);
  drawCentered(gfx, font, text, center, baseline);
  gfx.setTextColor(ink);
}

void drawCo2Advice(Adafruit_GFX& gfx, const GFXfont& font, int16_t co2,
                   int16_t center, int16_t baseline) {
  if (co2 == UNKNOWN_INT16) return;
  if (co2 < CO2_ELEVATED) {
    drawCentered(gfx, font, "THE AIR IS FRESH", center, baseline);
  } else {
    const char* text = co2 < CO2_HIGH ? "OPEN A WINDOW" : "OPEN A WINDOW NOW";
    drawPlaque(gfx, font, text, center, baseline);
  }
}

void drawOrnament(Adafruit_GFX& gfx, int16_t center, int16_t y,
                  int16_t halfWidth) {
  constexpr int16_t GAP = 7, DIAMOND = 3;
  if (halfWidth > GAP) {
    gfx.drawFastHLine(center - halfWidth, y, halfWidth - GAP, ink);
    gfx.drawFastHLine(center + GAP + 1, y, halfWidth - GAP, ink);
  }
  for (int16_t row = -DIAMOND; row <= DIAMOND; row++) {
    const int16_t half = DIAMOND - abs(row);
    gfx.drawFastHLine(center - half, y + row, 2 * half + 1, ink);
  }
}

void drawUpArrow(Adafruit_GFX& gfx, int16_t center, int16_t y,
                 int16_t height) {
  const int16_t head = height / 2;
  for (int16_t row = 0; row < head; row++) {
    const int16_t half = row * 2 / 3;
    gfx.drawFastHLine(center - half, y + row, 2 * half + 1, ink);
  }
  gfx.fillRect(center - 1, y + head, 3, height - head, ink);
}

void drawMoon(Adafruit_GFX& gfx, int16_t x, int16_t y, int16_t radius,
              uint16_t color) {
  // What is left of a disc after a smaller one, up and to the right, covers it.
  const float edge = radius - 0.3f;
  const float cover = radius * 0.82f, shift = radius * 0.36f;
  for (int16_t dy = -radius; dy <= radius; dy++) {
    for (int16_t dx = -radius; dx <= radius; dx++) {
      if (hypotf(dx, dy) > edge) continue;
      if (hypotf(dx - shift, dy + shift * 0.6f) < cover) continue;
      gfx.drawPixel(x + dx, y + dy, color);
    }
  }
}

void drawStar(Adafruit_GFX& gfx, int16_t x, int16_t y, int16_t length,
              uint16_t color) {
  gfx.drawFastHLine(x - length, y, 2 * length + 1, color);
  gfx.drawFastVLine(x, y - length, 2 * length + 1, color);
  const int16_t core = (length + 1) / 3;
  for (int16_t row = -core; row <= core; row++) {
    const int16_t half = core - abs(row);
    gfx.drawFastHLine(x - half, y + row, 2 * half + 1, color);
  }
}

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
