#include "sunrise.h"

#include <math.h>

#include "drawing.h"
#include "fonts/Jost10.h"
#include "fonts/Jost13.h"

namespace {

// The steps at which each part starts. Step 0 shows only the diamond.
constexpr int LINE_START = 1;
constexpr int SUN_START = 3;
constexpr int RAYS_START = 6;
constexpr int LINE_STEPS = SUN_START - LINE_START;
constexpr int SUN_STEPS = RAYS_START - SUN_START;
constexpr int RAYS_STEPS = SUNRISE_STEPS - RAYS_START;
// The thanks stay for about 12 seconds.
constexpr int THANKS_END = SUNRISE_STEPS + 8;

// Fine rays, one of them vertical. Every second one is long while its
// neighbours are short, and they slowly change places, like breathing.
constexpr int RAYS_PER_SIDE = 8;  // Beside the vertical one.
constexpr float RAY_PITCH =
    static_cast<float>(M_PI) / 2 / (RAYS_PER_SIDE + 0.5f);
constexpr float RAY_SHORTEST = 0.45f;  // Of the longest.
constexpr float TIP_HALF_WIDTH = 0.5f;
constexpr int BREATH_STEPS = 12;  // In and out again.

constexpr int16_t CLEARANCE = 5;  // From the line to the sun, for the diamond.

// The share of a part's movement that is done.
float progress(int step, int start, int steps) {
  return constrain(static_cast<float>(step - start + 1) / steps, 0.0f, 1.0f);
}

// Half a sun, with its flat side at y once it has risen.
void drawSun(Adafruit_GFX& gfx, int16_t center, int16_t y, float radius,
             float risen) {
  const float below = (1 - risen) * radius;  // How far its middle is under y.
  for (int16_t up = 0; up + below < radius; up++) {
    const float height = up + below;
    const int16_t half = sqrtf(radius * radius - height * height);
    gfx.drawFastHLine(center - half, y - up, 2 * half + 1, ink);
  }
}

// Rays that narrow to a point, from the inner radius outward. reach grows from
// 0 to 1 while they come out.
void drawRays(Adafruit_GFX& gfx, int16_t center, int16_t y, float inner,
              float outer, float reach, int breathStep) {
  const float swing =
      cosf(2 * static_cast<float>(M_PI) * breathStep / BREATH_STEPS);
  const float baseHalfWidth = inner * sinf(RAY_PITCH / 2) * 0.72f;

  for (int i = 0; i <= RAYS_PER_SIDE; i++) {
    const float angle = i * RAY_PITCH;  // From vertical.
    const float dx = sinf(angle), dy = cosf(angle);
    const float share = i % 2 == 0 ? (1 + swing) / 2 : (1 - swing) / 2;
    const float length = (outer - inner) * reach *
                         (RAY_SHORTEST + (1 - RAY_SHORTEST) * share);
    // Look only at the pixels around the ray, and mirror them to the left.
    const float end = inner + length, margin = baseHalfWidth + 1;
    const int16_t right = end * dx + margin, top = end * dy + margin;
    const int16_t left = fmaxf(0, inner * dx - margin);
    const int16_t bottom = fmaxf(0, inner * dy - margin);
    for (int16_t up = bottom; up <= top; up++) {
      for (int16_t x = left; x <= right; x++) {
        const float along = x * dx + up * dy - inner;
        if (along < 0 || along > length) continue;
        const float halfWidth =
            baseHalfWidth +
            (TIP_HALF_WIDTH - baseHalfWidth) * along / length;
        if (fabsf(x * dy - up * dx) > halfWidth) continue;
        gfx.drawPixel(center + x, y - up, ink);
        gfx.drawPixel(center - x, y - up, ink);
      }
    }
  }
}

}  // namespace

void drawSunrise(Adafruit_GFX& gfx, int16_t center, int16_t y,
                 int16_t halfWidth, int step) {
  drawOrnament(gfx, center, y,
               halfWidth * progress(step, LINE_START, LINE_STEPS));

  const float sun = halfWidth * 0.3f;
  if (step >= SUN_START) {
    drawSun(gfx, center, y - CLEARANCE, sun,
            progress(step, SUN_START, SUN_STEPS));
  }
  if (step >= RAYS_START) {
    drawRays(gfx, center, y - CLEARANCE, sun + 5, halfWidth,
             progress(step, RAYS_START, RAYS_STEPS),
             step < SUNRISE_STEPS ? 0 : step - SUNRISE_STEPS + 1);
  }
}

void drawSunriseText(Adafruit_GFX& gfx, int16_t center, int16_t baseline,
                     int step, bool thanks) {
  if (step < SUN_START) return;
  if (step >= THANKS_END) thanks = false;
  drawCentered(gfx, Jost13, thanks ? "THANK YOU" : "ONE MOMENT", center,
               baseline);
  if (step < RAYS_START) return;
  drawCentered(gfx, Jost10,
               thanks ? "FOR BRINGING ME HOME" : "MEASURING THE AIR", center,
               baseline + 18);
}
