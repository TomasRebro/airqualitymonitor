#include "dandelion.h"

#include <math.h>

#include "drawing.h"
#include "fonts/Jost10.h"
#include "fonts/Jost13.h"

namespace {

// When each part starts. The first picture shows only the diamond, and takes up
// to 2 seconds because it is a full refresh.
constexpr uint32_t LINE_START = 1500;
constexpr uint32_t STEM_START = 2500;
constexpr uint32_t BUDS_START = 4000;
constexpr uint32_t SEEDS_START = 5000;
constexpr uint32_t GUST_MS = 4500;  // At the end.
// The seeds on the right leave first. The last ones follow after this long.
constexpr uint32_t GUST_CROSSING_MS = 2000;
// The thanks stay for about 12 seconds.
constexpr uint32_t THANKS_END = 14500;

// About one per second on the custom board.
constexpr int SEEDS = 30;
constexpr int HAIRS = 5;  // At the tip of each seed.

// Sizes on the round screen. The square one scales them down.
constexpr float FULL_HALF_WIDTH = 112;
constexpr float STEM_HEIGHT = 78;
constexpr float LEAF_LENGTH = 34;
constexpr float LEAF_HALF_WIDTH = 7;
constexpr float CORE_RADIUS = 5;
constexpr float BUD_LENGTH = 4;

struct Point {
  float x, y;
};

// Angles are clockwise from straight up.
Point move(Point from, float angle, float distance) {
  return {from.x + distance * sinf(angle), from.y - distance * cosf(angle)};
}

void drawLine(Adafruit_GFX& gfx, Point a, Point b) {
  gfx.drawLine(lroundf(a.x), lroundf(a.y), lroundf(b.x), lroundf(b.y), ink);
}

// The share of a part's movement that is done.
float progress(uint32_t time, uint32_t start, uint32_t end) {
  if (time <= start) return 0;
  return fminf(1, static_cast<float>(time - start) / (end - start));
}

// A gently bent stem, of which the lower part has grown.
void drawStem(Adafruit_GFX& gfx, Point base, Point head, float bend,
              float grown) {
  const int16_t height = lroundf((base.y - head.y) * grown);
  for (int16_t up = 0; up <= height; up++) {
    const float share = up / (base.y - head.y);
    const float x = base.x + (head.x - base.x) * share +
                    bend * 4 * share * (1 - share);
    gfx.drawFastHLine(lroundf(x - 0.5f), lroundf(base.y) - up, 2, ink);
  }
}

// A leaf with coarse teeth that point back to the stem.
void drawLeaf(Adafruit_GFX& gfx, Point from, float angle, float bend,
              float length, float halfWidth) {
  constexpr float STEP = 0.4f, TEETH = 5.2f;
  for (float along = 0; along < length; along += STEP) {
    const float share = along / length;
    const float direction = angle + bend * share;
    const float tooth = fmodf(share * TEETH, 1);
    const float outline =
        sqrtf(sinf(static_cast<float>(M_PI) * share)) * (0.4f + 0.6f * tooth);
    const float across = direction + static_cast<float>(M_PI) / 2;
    const float half = halfWidth * outline;
    drawLine(gfx, move(from, across, half), move(from, across, -half));
    from = move(from, direction, STEP);
  }
}

// A stalk with a fan of fine hairs at its tip.
void drawSeed(Adafruit_GFX& gfx, Point root, float angle, float length,
              float hair) {
  constexpr float SPREAD = 0.95f;  // To each side.
  const Point tip = move(root, angle, length);
  drawLine(gfx, root, tip);
  for (int i = 0; i < HAIRS; i++) {
    const float turn = SPREAD * (2.0f * i / (HAIRS - 1) - 1);
    drawLine(gfx, tip, move(tip, angle + turn, hair));
  }
}

// A seed in the wind, some time after it left the flower. It's gone before it
// touches the screen's frame, which is a little further from base than the ends
// of the line.
void drawFlyingSeed(Adafruit_GFX& gfx, Point from, Point base, int number,
                    uint32_t time, int16_t halfWidth) {
  const float scale = halfWidth / FULL_HALF_WIDTH;
  const float t = time / 500.0f;
  const float rise = 0.5f + 0.6f * (number % 4);  // Each takes its own way.
  const Point seed = {from.x + scale * (10 * t + 2.2f * t * t),
                      from.y - scale * (rise * t + 3 * sinf(t + number))};
  const float angle = 0.5f + 0.25f * sinf(t + number);
  const Point tip = move(seed, angle, 11 * scale);
  if (hypotf(tip.x - base.x, tip.y - base.y) > halfWidth + 5) return;
  drawSeed(gfx, seed, angle, 11 * scale, 7 * scale);
  gfx.fillRect(lroundf(seed.x) - 1, lroundf(seed.y) - 1, 2, 2, ink);
}

}  // namespace

void drawDandelion(Adafruit_GFX& gfx, int16_t center, int16_t y,
                   int16_t halfWidth, uint32_t time, uint32_t duration) {
  drawOrnament(gfx, center, y,
               halfWidth * progress(time, LINE_START, STEM_START));
  if (time < STEM_START) return;

  const float scale = halfWidth / FULL_HALF_WIDTH;
  const uint32_t gustStart = duration - GUST_MS;
  const float wind = progress(time, gustStart, gustStart + 1500);
  const Point base = {static_cast<float>(center), y - 1.0f};
  const Point head = {base.x + 6 * scale * wind,
                      base.y - scale * (STEM_HEIGHT - wind)};

  const float grown = progress(time, STEM_START, BUDS_START);
  drawStem(gfx, base, head, scale * (3 * wind - 4), grown);
  for (int side = -1; side <= 1; side += 2) {
    drawLeaf(gfx, base, side * 1.1f, side * 0.35f, LEAF_LENGTH * scale * grown,
             LEAF_HALF_WIDTH * scale);
  }
  if (time < BUDS_START) return;

  const float core = CORE_RADIUS * scale;
  gfx.fillCircle(lroundf(head.x), lroundf(head.y), lroundf(core), ink);
  for (int i = 0; i < SEEDS; i++) {
    const float angle = (i + 0.5f) * 2 * static_cast<float>(M_PI) / SEEDS;
    const Point root = move(head, angle, core + 1);
    const uint32_t opens =
        SEEDS_START + (gustStart - SEEDS_START) * i / SEEDS;
    if (time < opens) {
      drawLine(gfx, root, move(root, angle, BUD_LENGTH * scale));
      continue;
    }
    // Every second seed is shorter, so there is room for their hairs.
    const float length = (i % 2 == 0 ? 33 : 21) * scale;
    const uint32_t leaves =
        gustStart + GUST_CROSSING_MS * (1 - sinf(angle)) / 2;
    if (time < leaves) {
      drawSeed(gfx, root, angle, length, (i % 2 == 0 ? 7 : 5.5f) * scale);
      continue;
    }
    drawFlyingSeed(gfx, move(root, angle, length * 0.6f), base, i,
                   time - leaves, halfWidth);
  }
}

void drawStartUpText(Adafruit_GFX& gfx, int16_t center, int16_t baseline,
                     uint32_t time, bool thanks) {
  if (time < STEM_START) return;
  if (time >= THANKS_END) thanks = false;
  drawCentered(gfx, Jost13, thanks ? "THANK YOU" : "ONE MOMENT", center,
               baseline);
  if (time < BUDS_START) return;
  drawCentered(gfx, Jost10,
               thanks ? "FOR BRINGING ME HOME" : "MEASURING THE AIR", center,
               baseline + 18);
}

bool isDandelionCalm(uint32_t time, uint32_t duration) {
  if (time < SEEDS_START) return false;
  return time < duration - GUST_MS || time >= duration;
}
