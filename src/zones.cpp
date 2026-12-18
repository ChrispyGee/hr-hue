#include "zones.h"

int ZoneTracker::threshold(int i) const {
  return (int)(p_.pct[i] * p_.maxHr / 100.0f + 0.5f);
}

float ZoneTracker::level(int z, int bpm) const {
  float lo = z > 0 ? threshold(z - 1) : threshold(0) * 0.6f;
  float hi = z < 5 ? threshold(z) : p_.maxHr;
  if (hi <= lo) return 1.0f;
  float v = (bpm - lo) / (hi - lo);
  return v < 0 ? 0 : (v > 1 ? 1 : v);
}

int ZoneTracker::update(int bpm, uint32_t nowMs) {
  int z = cur_;
  while (z < 5 && bpm >= threshold(z)) z++;
  while (z > 0 && bpm < threshold(z - 1) - p_.hystBpm) z--;
  if (z == cur_) {
    pending_ = -1;
  } else if (p_.dwellMs == 0) {
    cur_ = z;
    pending_ = -1;
  } else if (z != pending_) {
    pending_ = z;
    since_ = nowMs;
  } else if ((uint32_t)(nowMs - since_) >= p_.dwellMs) {
    cur_ = z;
    pending_ = -1;
  }
  return cur_;
}

bool PlugTracker::update(int bpm, uint32_t nowMs) {
  bool want = state_ ? !(bpm <= off_) : (bpm >= on_);
  if (want == state_) {
    pending_ = -1;
  } else if (dwell_ == 0) {
    state_ = want;
    pending_ = -1;
  } else if (pending_ != (int)want) {
    pending_ = (int)want;
    since_ = nowMs;
  } else if ((uint32_t)(nowMs - since_) >= dwell_) {
    state_ = want;
    pending_ = -1;
  }
  return state_;
}

void sanitizeZonePct(float pct[5]) {
  float prev = 10.0f;
  for (int i = 0; i < 5; i++) {
    float v = pct[i];
    if (!(v >= prev)) v = prev;  // also catches NaN
    if (v > 100.0f) v = 100.0f;
    pct[i] = v;
    prev = v;
  }
}
