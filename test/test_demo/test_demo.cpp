#include <unity.h>
#include "demo.h"
#include "zones.h"

void setUp() {}
void tearDown() {}

static DemoPlan mk(uint32_t hold = 8000, uint32_t ramp = 3000) {
  DemoPlan p;
  demoBuild(ZoneParams(), hold, ramp, p);
  return p;
}

void test_plan_shape() {
  auto p = mk();
  TEST_ASSERT_EQUAL(11, p.n);
  const int want[11] = {0, 1, 2, 3, 4, 5, 4, 3, 2, 1, 0};
  for (int i = 0; i < 11; i++) TEST_ASSERT_EQUAL(want[i], p.zone[i]);
}

void test_waypoints_sit_inside_their_zone() {
  ZoneParams zp;  // max 190, thresholds 95,114,133,152,171
  ZoneTracker t;
  t.configure(zp);
  auto p = mk();
  for (int i = 0; i < p.n; i++) {
    int z = 0;
    for (int k = 0; k < 5; k++) if (p.bpm[i] >= t.threshold(k)) z = k + 1;
    TEST_ASSERT_EQUAL(p.zone[i], z);
    TEST_ASSERT_TRUE(p.bpm[i] <= zp.maxHr);
  }
}

void test_waypoints_clear_hysteresis_band() {
  ZoneParams zp;
  ZoneTracker t;
  t.configure(zp);
  auto p = mk();
  for (int i = 0; i < p.n; i++) {
    int z = p.zone[i];
    if (z > 0) TEST_ASSERT_TRUE(p.bpm[i] - t.threshold(z - 1) > zp.hystBpm);
    if (z < 5) TEST_ASSERT_TRUE(t.threshold(z) - p.bpm[i] > zp.hystBpm);
  }
}

void test_duration_and_finish() {
  auto p = mk(8000, 3000);
  TEST_ASSERT_EQUAL_UINT32(11 * 8000 + 10 * 3000, demoDurationMs(p));
  int bpm, step;
  TEST_ASSERT_TRUE(demoAt(p, demoDurationMs(p) - 1, bpm, step));
  TEST_ASSERT_FALSE(demoAt(p, demoDurationMs(p), bpm, step));
}

void test_hold_and_ramp() {
  auto p = mk(8000, 3000);
  int bpm, step;
  demoAt(p, 0, bpm, step);
  TEST_ASSERT_EQUAL(p.bpm[0], bpm);
  TEST_ASSERT_EQUAL(0, step);
  demoAt(p, 7999, bpm, step);
  TEST_ASSERT_EQUAL(p.bpm[0], bpm);
  demoAt(p, 9500, bpm, step);  // halfway up the first ramp
  TEST_ASSERT_EQUAL(1, step);
  TEST_ASSERT_INT_WITHIN(1, (p.bpm[0] + p.bpm[1]) / 2, bpm);
  demoAt(p, 11000, bpm, step);  // start of waypoint 1
  TEST_ASSERT_EQUAL(p.bpm[1], bpm);
}

void test_ramps_down_on_the_way_back() {
  auto p = mk(8000, 3000);
  int bpm, step;
  uint32_t peak = 5 * 11000 + 8000 + 1500;  // halfway from zone 5 to zone 4
  demoAt(p, peak, bpm, step);
  TEST_ASSERT_TRUE(bpm < p.bpm[5] && bpm > p.bpm[6]);
  TEST_ASSERT_EQUAL(6, step);
}

// Drive the real zone tracker with the demo, as the control loop does, and check it visits every zone in order.
void test_zone_tracker_follows_the_sweep() {
  ZoneParams zp;
  zp.dwellMs = 4000;
  ZoneTracker t;
  t.configure(zp);
  auto p = mk(zp.dwellMs + 2000);
  int seen[40], ns = 0, last = -1;
  for (uint32_t ms = 0;; ms += 200) {
    int bpm, step;
    if (!demoAt(p, ms, bpm, step)) break;
    int z = t.update(bpm, ms);
    if (z != last) { seen[ns++] = z; last = z; }
  }
  const int want[11] = {0, 1, 2, 3, 4, 5, 4, 3, 2, 1, 0};
  TEST_ASSERT_EQUAL(11, ns);
  for (int i = 0; i < 11; i++) TEST_ASSERT_EQUAL(want[i], seen[i]);
}

void test_respects_custom_max_hr() {
  ZoneParams zp;
  zp.maxHr = 160;
  DemoPlan p;
  demoBuild(zp, 8000, 3000, p);
  TEST_ASSERT_TRUE(p.bpm[5] <= 160);
  TEST_ASSERT_TRUE(p.bpm[5] > 0.9f * 160);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_plan_shape);
  RUN_TEST(test_waypoints_sit_inside_their_zone);
  RUN_TEST(test_waypoints_clear_hysteresis_band);
  RUN_TEST(test_duration_and_finish);
  RUN_TEST(test_hold_and_ramp);
  RUN_TEST(test_ramps_down_on_the_way_back);
  RUN_TEST(test_zone_tracker_follows_the_sweep);
  RUN_TEST(test_respects_custom_max_hr);
  return UNITY_END();
}
