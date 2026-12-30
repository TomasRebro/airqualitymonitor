// Drawing helpers shared by the square and the round screen.
#pragma once

#include <Adafruit_GFX.h>

#include "screen.h"

constexpr uint16_t BLACK = 0x0000;
constexpr uint16_t WHITE = 0xFFFF;
// The screens swap these when the battery is critical.
extern uint16_t ink;
extern uint16_t paper;

// A measured value as text. Empty while the sensor doesn't know it yet.
struct Value {
  char text[12] = "";
  bool known() const { return text[0] != '\0'; }
};

Value makeValue(bool known, float number, int decimals);
Value pmValue(uint16_t raw);

struct Extent {
  int16_t left;  // offset of the first inked pixel from the cursor
  int16_t width;
};

Extent measure(Adafruit_GFX& gfx, const GFXfont& font, const char* text);

// Draws text whose first inked pixel is at x.
void drawText(Adafruit_GFX& gfx, const GFXfont& font, const char* text,
              int16_t x, int16_t baseline);
void drawCentered(Adafruit_GFX& gfx, const GFXfont& font, const char* text,
                  int16_t center, int16_t baseline);
// White text on a black plaque.
void drawPlaque(Adafruit_GFX& gfx, const GFXfont& font, const char* text,
                int16_t center, int16_t baseline);
void drawUnknown(Adafruit_GFX& gfx, int16_t center, int16_t y, int16_t width);

// "CO2 PPM", with a small 2.
void drawCo2Label(Adafruit_GFX& gfx, int16_t center, int16_t baseline);
// What to do about the CO2 level: plain text while all is well, a plaque when
// it's time to open a window. Draws nothing while CO2 is unknown.
void drawCo2Advice(Adafruit_GFX& gfx, const GFXfont& font, int16_t co2,
                   int16_t center, int16_t baseline);

// A horizontal line with a small diamond in the middle.
void drawOrnament(Adafruit_GFX& gfx, int16_t center, int16_t y,
                  int16_t halfWidth);
// An arrow that points up, with its tip at y.
void drawUpArrow(Adafruit_GFX& gfx, int16_t center, int16_t y, int16_t height);
// A crescent moon.
void drawMoon(Adafruit_GFX& gfx, int16_t x, int16_t y, int16_t radius,
              uint16_t color);
// A star with four thin points of the given length.
void drawStar(Adafruit_GFX& gfx, int16_t x, int16_t y, int16_t length,
              uint16_t color);
// A battery outline of the given size, filled from the left.
void drawGauge(Adafruit_GFX& gfx, int16_t x, int16_t y, int16_t width,
               int16_t height, int16_t border, int percent, uint16_t color);
void drawBolt(Adafruit_GFX& gfx, int16_t x, int16_t y);
