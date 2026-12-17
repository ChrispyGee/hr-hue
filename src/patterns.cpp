#include "patterns.h"
#include <math.h>
#include <string.h>

static const char* kNames[PAT_COUNT] = {"gradient", "solid", "bands", "mirror", "reverse", "level"};

const char* patternName(uint8_t p) { return p < PAT_COUNT ? kNames[p] : kNames[0]; }

int patternFromName(const char* s) {
  if (!s) return PAT_GRADIENT;
  for (int i = 0; i < PAT_COUNT; i++)
    if (!strcmp(s, kNames[i])) return i;
  return PAT_GRADIENT;
}

uint32_t mixRgb(uint32_t a, uint32_t b, float t) {
  uint32_t out = 0;
  for (int sh = 16; sh >= 0; sh -= 8) {
    float x = (a >> sh) & 255, y = (b >> sh) & 255;
    out |= ((uint32_t)lroundf(x + (y - x) * t) & 255) << sh;
  }
  return out;
}

uint32_t scaleRgb(uint32_t c, float k) {
  uint32_t out = 0;
  for (int sh = 16; sh >= 0; sh -= 8)
    out |= ((uint32_t)lroundf(((c >> sh) & 255) * k) & 255) << sh;
  return out;
}

static uint32_t sample(const uint32_t* p, int n, float t) {
  if (n <= 1) return p[0];
  if (t < 0) t = 0;
  if (t > 1) t = 1;
  float f = t * (n - 1);
  int i = (int)f;
  if (i > n - 2) i = n - 2;
  return mixRgb(p[i], p[i + 1], f - i);
}

void buildPattern(uint8_t pattern, const uint32_t* pal, int palN, int points,
                  float level, uint32_t* out) {
  if (palN < 1) palN = 1;
  int cnt = (int)lroundf(level * points);
  if (cnt < 1) cnt = 1;
  for (int i = 0; i < points; i++) {
    float t = points > 1 ? (float)i / (points - 1) : 0.0f;
    switch (pattern) {
      case PAT_SOLID: out[i] = pal[0]; break;
      case PAT_BANDS: {
        int idx = (int)(((i + 0.5f) / points) * palN);
        out[i] = pal[idx >= palN ? palN - 1 : idx];
        break;
      }
      case PAT_MIRROR: out[i] = sample(pal, palN, t < 0.5f ? t * 2 : (1 - t) * 2); break;
      case PAT_REVERSE: out[i] = sample(pal, palN, 1 - t); break;
      case PAT_LEVEL: {
        uint32_t c = sample(pal, palN, t);
        out[i] = i < cnt ? c : scaleRgb(c, 0.08f);
        break;
      }
      default: out[i] = sample(pal, palN, t); break;
    }
  }
}
