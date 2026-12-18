#include "demo.h"

void demoBuild(const ZoneParams& zp, uint32_t holdMs, uint32_t rampMs, DemoPlan& out) {
  out.holdMs = holdMs;
  out.rampMs = rampMs;
  // Zone z (1..5) spans pct[z-1] .. pct[z] (zone 5 runs to 100%). Rest sits below pct[0].
  auto at = [&](float pct) { return (int)(pct * zp.maxHr / 100.0f + 0.5f); };
  int mid[6];
  mid[0] = at(zp.pct[0] * 0.85f);
  for (int z = 1; z <= 5; z++) {
    float lo = zp.pct[z - 1];
    float hi = z < 5 ? zp.pct[z] : 100.0f;
    mid[z] = at((lo + hi) / 2.0f);
  }
  static const int order[11] = {0, 1, 2, 3, 4, 5, 4, 3, 2, 1, 0};
  out.n = 11;
  for (int i = 0; i < out.n; i++) {
    out.zone[i] = order[i];
    out.bpm[i] = mid[order[i]];
  }
}

uint32_t demoDurationMs(const DemoPlan& p) {
  if (p.n <= 0) return 0;
  return p.n * p.holdMs + (p.n - 1) * p.rampMs;
}

bool demoAt(const DemoPlan& p, uint32_t elapsedMs, int& bpm, int& step) {
  if (p.n <= 0 || elapsedMs >= demoDurationMs(p)) return false;
  uint32_t seg = p.holdMs + p.rampMs;
  int i = elapsedMs / seg;
  uint32_t t = elapsedMs % seg;
  if (i >= p.n - 1) {  // last waypoint: hold only
    bpm = p.bpm[p.n - 1];
    step = p.n - 1;
    return true;
  }
  if (t < p.holdMs) {
    bpm = p.bpm[i];
    step = i;
  } else {
    float f = (float)(t - p.holdMs) / (float)p.rampMs;
    bpm = (int)(p.bpm[i] + f * (p.bpm[i + 1] - p.bpm[i]) + (p.bpm[i + 1] >= p.bpm[i] ? 0.5f : -0.5f));
    step = i + 1;
  }
  return true;
}
