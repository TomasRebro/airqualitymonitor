#include "drawing.h"

#include <math.h>
#include <stdio.h>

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

void drawOrnament(Adafruit_GFX& gfx, int16_t center, int16_t y,
                  int16_t halfWidth) {
  constexpr int16_t GAP = 7, DIAMOND = 3;
  gfx.drawFastHLine(center - halfWidth, y, halfWidth - GAP, ink);
  gfx.drawFastHLine(center + GAP + 1, y, halfWidth - GAP, ink);
  for (int16_t row = -DIAMOND; row <= DIAMOND; row++) {
    const int16_t half = DIAMOND - abs(row);
    gfx.drawFastHLine(center - half, y + row, 2 * half + 1, ink);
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
