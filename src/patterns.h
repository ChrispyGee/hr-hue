#pragma once
#include <stdint.h>

// Gradient-strip patterns. Pure logic (host-testable).
enum Pattern : uint8_t {
  PAT_GRADIENT = 0,  // palette spread smoothly along the strip
  PAT_SOLID,         // first palette colour everywhere
  PAT_BANDS,         // palette colours as equal blocks (edges blend over one segment)
  PAT_MIRROR,        // gradient that is symmetric about the centre
  PAT_REVERSE,       // gradient running the other way
  PAT_LEVEL,         // bar graph: lit up to `level`, rest dimmed
  PAT_COUNT
};

const char* patternName(uint8_t p);
int patternFromName(const char* s);  // unknown -> PAT_GRADIENT

uint32_t mixRgb(uint32_t a, uint32_t b, float t);
uint32_t scaleRgb(uint32_t c, float k);

// Fills out[0..points-1] with 0xRRGGBB. level is 0..1 (only used by PAT_LEVEL).
void buildPattern(uint8_t pattern, const uint32_t* pal, int palN, int points,
                  float level, uint32_t* out);
