#include <unity.h>
#include "zones.h"

void setUp() {}
void tearDown() {}

static ZoneTracker mk() {
  ZoneTracker t;
  ZoneParams p;  // max 190: thresholds 95,114,133,152,171
  p.dwellMs = 1000;
  t.configure(p);
  return t;
}

void test_thresholds() {
  auto t = mk();
  TEST_ASSERT_EQUAL(95, t.threshold(0));
  TEST_ASSERT_EQUAL(171, t.threshold(4));
}

void test_dwell_before_commit() {
  auto t = mk();
  TEST_ASSERT_EQUAL(0, t.update(140, 0));      // candidate zone 3, starts timer
  TEST_ASSERT_EQUAL(0, t.update(140, 500));    // not yet
  TEST_ASSERT_EQUAL(3, t.update(140, 1000));   // committed
}

void test_flicker_resets_timer() {
  auto t = mk();
  t.update(140, 0);
  t.update(100, 600);                          // candidate changes to zone 1
  TEST_ASSERT_EQUAL(0, t.update(140, 1100));   // timer restarted at 1100
  TEST_ASSERT_EQUAL(3, t.update(140, 2100));
}

void test_hysteresis_down() {
  auto t = mk();
  t.update(140, 0); t.update(140, 1000);       // zone 3 (>=133)
  TEST_ASSERT_EQUAL(3, t.update(131, 2000));   // 131 >= 133-3, stays
  TEST_ASSERT_EQUAL(3, t.update(131, 9000));
  t.update(129, 10000);                        // < 130, wants zone 2
  TEST_ASSERT_EQUAL(2, t.update(129, 11000));
}

void test_plug_hysteresis_and_dwell() {
  PlugTracker p;
  p.configure(150, 140, 1000);
  TEST_ASSERT_FALSE(p.update(155, 0));
  TEST_ASSERT_TRUE(p.update(155, 1000));
  TEST_ASSERT_TRUE(p.update(145, 2000));       // inside band: stays on
  TEST_ASSERT_TRUE(p.update(145, 9000));
  p.update(139, 10000);
  TEST_ASSERT_FALSE(p.update(139, 11000));
}

void test_jump_multiple_zones() {
  auto t = mk();
  t.update(180, 0);
  TEST_ASSERT_EQUAL(5, t.update(180, 1000));   // straight to zone 5 (>=171)
}

void test_millis_wraparound() {
  auto t = mk();
  uint32_t start = 0xFFFFFF00u;                // timer straddles the 32-bit wrap
  t.update(140, start);
  TEST_ASSERT_EQUAL(0, t.update(140, start + 500));
  TEST_ASSERT_EQUAL(3, t.update(140, start + 1000));
}

void test_reset_returns_to_rest() {
  auto t = mk();
  t.update(140, 0); t.update(140, 1000);
  TEST_ASSERT_EQUAL(3, t.zone());
  t.reset();
  TEST_ASSERT_EQUAL(0, t.zone());
}

void test_custom_max_hr_moves_thresholds() {
  ZoneTracker t;
  ZoneParams p;
  p.maxHr = 200;
  t.configure(p);
  TEST_ASSERT_EQUAL(100, t.threshold(0));
  TEST_ASSERT_EQUAL(180, t.threshold(4));
}

void test_plug_no_flap_inside_band() {
  PlugTracker p;
  p.configure(150, 140, 0);
  TEST_ASSERT_TRUE(p.update(151, 0));
  for (int i = 0; i < 20; i++) TEST_ASSERT_TRUE(p.update(141 + (i % 8), 10 + i));
  TEST_ASSERT_FALSE(p.update(140, 100));
}

void test_sanitize_zone_pct() {
  float good[5] = {50, 60, 70, 80, 90};
  sanitizeZonePct(good);
  TEST_ASSERT_EQUAL_FLOAT(50, good[0]);
  TEST_ASSERT_EQUAL_FLOAT(90, good[4]);
  float bpm[5] = {100, 120, 130, 140, 150};  // bpm typed into the percent fields
  sanitizeZonePct(bpm);
  for (int i = 0; i < 5; i++) TEST_ASSERT_EQUAL_FLOAT(100, bpm[i]);
  float low[5] = {0, -5, 60, 55, 70};
  sanitizeZonePct(low);
  TEST_ASSERT_EQUAL_FLOAT(10, low[0]);
  TEST_ASSERT_EQUAL_FLOAT(10, low[1]);
  TEST_ASSERT_EQUAL_FLOAT(60, low[2]);
  TEST_ASSERT_EQUAL_FLOAT(60, low[3]);
  TEST_ASSERT_EQUAL_FLOAT(70, low[4]);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_thresholds);
  RUN_TEST(test_dwell_before_commit);
  RUN_TEST(test_flicker_resets_timer);
  RUN_TEST(test_hysteresis_down);
  RUN_TEST(test_plug_hysteresis_and_dwell);
  RUN_TEST(test_jump_multiple_zones);
  RUN_TEST(test_millis_wraparound);
  RUN_TEST(test_reset_returns_to_rest);
  RUN_TEST(test_custom_max_hr_moves_thresholds);
  RUN_TEST(test_plug_no_flap_inside_band);
  RUN_TEST(test_sanitize_zone_pct);
  return UNITY_END();
}
