// The start-up animation: an Art Deco sun that rises over the screen's
// ornament line, and whose rays then slowly breathe in and out.
#pragma once

#include <Adafruit_GFX.h>

// A new picture takes the display about half a second, so the sunrise has few
// steps. After these the sun is up, and further steps make the rays breathe.
constexpr int SUNRISE_STEPS = 11;

// The sun stands in the middle of the line at y. Its rays, like the line, reach
// halfWidth from there.
void drawSunrise(Adafruit_GFX& gfx, int16_t center, int16_t y,
                 int16_t halfWidth, int step);
// "One moment", under the line, once the sun appears. With thanks, it first
// thanks the owner for a while.
void drawSunriseText(Adafruit_GFX& gfx, int16_t center, int16_t baseline,
                     int step, bool thanks);
