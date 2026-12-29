#include "statusled.h"

static const uint8_t kLevelScale[kLedLevels] = {0, 8, 32, 96};  // of 255: the LED is very bright at full power

// 0..255 brightness factor for a slow pulse: a triangle wave, squared so it looks even to the eye.
static uint32_t pulse(uint32_t ms) {
  uint32_t t = ms % kLedPulseMs;
  uint32_t half = kLedPulseMs / 2;
  uint32_t tri = t < half ? t * 255 / half : (kLedPulseMs - t) * 255 / half;  // 0..255
  uint32_t sq = tri * tri / 255;                                              // 0..255
  return 30 + sq * (255 - 30) / 255;                                          // never fully dark
}

// True while the zone pattern has the LED switched off. Flash k (from 0) is off in the second half of its step.
static bool zoneFlashOff(int zone, uint32_t ms) {
  if (zone <= 0) return false;
  uint32_t t = ms % kLedZoneCycleMs;
  uint32_t k = t / kLedFlashStepMs;
  return k < (uint32_t)zone && (t % kLedFlashStepMs) >= kLedFlashStepMs / 2;
}

static LedRgb scaled(uint8_t r, uint8_t g, uint8_t b, uint32_t factor, int level) {
  if (level <= 0) return {};
  if (level >= kLedLevels) level = kLedLevels - 1;
  uint32_t k = (uint32_t)kLevelScale[level] * factor;  // /255/255
  LedRgb o;
  o.r = (uint8_t)(r * k / 65025);
  o.g = (uint8_t)(g * k / 65025);
  o.b = (uint8_t)(b * k / 65025);
  return o;
}

LedRgb ledColour(const LedInputs& in, uint32_t ms, int level) {
  if (!in.wifiUp) return scaled(255, 0, 0, 255, level);                                          // red
  if (in.bleConnected) {
    if (!in.bridgeOk) return scaled(0, 0, 255, pulse(ms), level);                                // pulsing blue
    int z = in.signal ? in.zone : 0;
    return scaled(0, 0, 255, zoneFlashOff(z, ms) ? 0 : 255, level);                              // blue, zone flashes
  }
  if (!in.bridgeOk) return scaled(255, 110, 0, pulse(ms), level);                                // pulsing amber
  return scaled(255, 110, 0, 255, level);                                                        // solid amber
}
