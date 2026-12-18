#pragma once
#include <stdint.h>

// Pure logic (no Arduino dependencies) so it can be unit-tested on the host.
constexpr int kZoneCount = 6;  // 0 = rest (below zone 1), 1..5 = zones

struct ZoneParams {
  int maxHr = 190;
  float pct[5] = {50, 60, 70, 80, 90};  // lower bound of zones 1..5, % of maxHr
  int hystBpm = 3;                       // bpm below a boundary needed to step down
  uint32_t dwellMs = 4000;               // a change must hold this long to commit
};

// Keep zone lower bounds (percent of max HR) sane: each within 10..100 and never below the one before it.
// Guards against bpm values typed into the percent fields.
void sanitizeZonePct(float pct[5]);

class ZoneTracker {
 public:
  void configure(const ZoneParams& p) { p_ = p; }
  void reset() { cur_ = 0; pending_ = -1; }
  int update(int bpm, uint32_t nowMs);
  int zone() const { return cur_; }
  int threshold(int i) const;  // bpm lower bound of zone i+1, i in 0..4
  // Fraction (0..1) of the way through zone z for this bpm.
  float level(int z, int bpm) const;

 private:
  ZoneParams p_;
  int cur_ = 0;
  int pending_ = -1;
  uint32_t since_ = 0;
};

class PlugTracker {
 public:
  void configure(int onBpm, int offBpm, uint32_t dwellMs) {
    on_ = onBpm; off_ = offBpm; dwell_ = dwellMs;
  }
  void reset(bool on = false) { state_ = on; pending_ = -1; }
  bool update(int bpm, uint32_t nowMs);
  bool on() const { return state_; }

 private:
  int on_ = 150, off_ = 140;
  uint32_t dwell_ = 5000;
  bool state_ = false;
  int pending_ = -1;
  uint32_t since_ = 0;
};
