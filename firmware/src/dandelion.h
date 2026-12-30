// The start-up animation: a dandelion that keeps time. It grows on the screen's
// ornament line and opens its seeds one by one, clockwise, while the sensors get
// ready. At the end a gust of wind carries them all away.
#pragma once

#include <Adafruit_GFX.h>

// Times are in milliseconds since the first picture. The animation takes
// duration, which must be at least 10 seconds. After that the flower is bare.

// The flower stands in the middle of the line at y. halfWidth is the line's, and
// sets the size of the flower too.
void drawDandelion(Adafruit_GFX& gfx, int16_t center, int16_t y,
                   int16_t halfWidth, uint32_t time, uint32_t duration);
// "One moment", under the line, once the flower appears. With thanks, it first
// thanks the owner for a while.
void drawStartUpText(Adafruit_GFX& gfx, int16_t center, int16_t baseline,
                     uint32_t time, bool thanks);
// Whether one picture per second is enough, because at most a seed opens. While
// the flower grows and in the wind, draw as fast as the display allows.
bool isDandelionCalm(uint32_t time, uint32_t duration);
