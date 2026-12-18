#pragma once
#include <stdint.h>
#include "zones.h"

// Demo sweep: a scripted heart rate that climbs from rest through zones 1..5 and back down again.
// Pure logic (no Arduino dependencies) so it can be unit-tested on the host. The firmware feeds the
// resulting bpm through the normal zone and on/off logic, so the demo shows what a real workout does.

constexpr int kDemoMaxSteps = 12;

struct DemoPlan {
  int n = 0;                     // number of waypoints
  int bpm[kDemoMaxSteps] = {0};  // heart rate held at each waypoint
  int zone[kDemoMaxSteps] = {0}; // zone that bpm falls in (0 = rest)
  uint32_t holdMs = 8000;        // time held at each waypoint
  uint32_t rampMs = 3000;        // time spent moving between waypoints
};

// Waypoints: rest, 1, 2, 3, 4, 5, 4, 3, 2, 1, rest. Each sits in the middle of its zone, so the
// hysteresis band never decides which zone shows.
void demoBuild(const ZoneParams& zp, uint32_t holdMs, uint32_t rampMs, DemoPlan& out);

uint32_t demoDurationMs(const DemoPlan& p);

// Heart rate at elapsedMs. Returns false once the sweep has finished. `step` is the waypoint being
// held, or the one being approached during a ramp.
bool demoAt(const DemoPlan& p, uint32_t elapsedMs, int& bpm, int& step);
