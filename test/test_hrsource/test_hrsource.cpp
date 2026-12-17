#include <unity.h>
#include "hrsource.h"

void setUp() {}
void tearDown() {}

static HrSample S(int bpm, uint32_t age, bool valid = true) { HrSample s; s.valid = valid; s.bpm = bpm; s.ageMs = age; return s; }
static const uint32_t T = 10000;

void test_auto_prefers_ble() {
  HrPick p = pickHr(HR_AUTO, S(120, 500), S(130, 500), T);
  TEST_ASSERT_TRUE(p.signal); TEST_ASSERT_EQUAL(120, p.bpm); TEST_ASSERT_EQUAL(HRS_BLE, p.source);
}
void test_auto_falls_back_to_network() {
  HrPick p = pickHr(HR_AUTO, S(120, 20000), S(130, 500), T);   // BLE stale
  TEST_ASSERT_EQUAL(130, p.bpm); TEST_ASSERT_EQUAL(HRS_NET, p.source);
  p = pickHr(HR_AUTO, S(0, 0, false), S(131, 100), T);          // BLE never connected
  TEST_ASSERT_EQUAL(HRS_NET, p.source);
}
void test_ble_only_ignores_network() {
  HrPick p = pickHr(HR_BLE, S(0, 0, false), S(130, 100), T);
  TEST_ASSERT_FALSE(p.signal); TEST_ASSERT_EQUAL(HRS_NONE, p.source);
}
void test_network_only_ignores_ble() {
  HrPick p = pickHr(HR_NET, S(120, 100), S(0, 0, false), T);
  TEST_ASSERT_FALSE(p.signal);
  p = pickHr(HR_NET, S(120, 100), S(140, 100), T);
  TEST_ASSERT_EQUAL(HRS_NET, p.source); TEST_ASSERT_EQUAL(140, p.bpm);
}
void test_timeout_boundary_and_zero_bpm() {
  TEST_ASSERT_TRUE(pickHr(HR_NET, S(0, 0, false), S(100, T - 1), T).signal);
  TEST_ASSERT_FALSE(pickHr(HR_NET, S(0, 0, false), S(100, T), T).signal);
  TEST_ASSERT_FALSE(pickHr(HR_AUTO, S(0, 10), S(0, 10), T).signal);   // bpm 0 = no contact
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_auto_prefers_ble);
  RUN_TEST(test_auto_falls_back_to_network);
  RUN_TEST(test_ble_only_ignores_network);
  RUN_TEST(test_network_only_ignores_ble);
  RUN_TEST(test_timeout_boundary_and_zero_bpm);
  return UNITY_END();
}
