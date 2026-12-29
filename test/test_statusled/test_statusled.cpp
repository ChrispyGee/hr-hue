#include <unity.h>
#include "statusled.h"

void setUp() {}
void tearDown() {}

static LedInputs in(bool wifi, bool bridge, bool ble, bool signal = false, int zone = 0) {
  LedInputs i; i.wifiUp = wifi; i.bridgeOk = bridge; i.bleConnected = ble; i.signal = signal; i.zone = zone; return i;
}
static int brightness(const LedRgb& c) { return c.r + c.g + c.b; }

void test_red_without_wifi() {
  // Whatever else is true, no Wi-Fi is red and only red.
  LedRgb c = ledColour(in(false, true, true, true, 3), 1234, 2);
  TEST_ASSERT_TRUE(c.r > 0);
  TEST_ASSERT_EQUAL(0, c.g);
  TEST_ASSERT_EQUAL(0, c.b);
  TEST_ASSERT_TRUE(ledColour(in(false, false, false), 0, 2) == ledColour(in(false, false, false), 777, 2));  // solid
}

void test_solid_amber_bridge_ok_no_ble() {
  LedRgb a = ledColour(in(true, true, false), 0, 2);
  TEST_ASSERT_TRUE(a.r > 0 && a.g > 0);
  TEST_ASSERT_EQUAL(0, a.b);
  TEST_ASSERT_TRUE(a.r > a.g);  // amber, not yellow
  for (uint32_t t = 0; t < 6000; t += 37) TEST_ASSERT_TRUE(ledColour(in(true, true, false), t, 2) == a);
}

void test_pulsing_amber_searching_for_bridge() {
  int lo = 100000, hi = 0;
  for (uint32_t t = 0; t < kLedPulseMs; t += 10) {
    LedRgb c = ledColour(in(true, false, false), t, 3);
    TEST_ASSERT_EQUAL(0, c.b);
    int b = brightness(c);
    if (b < lo) lo = b;
    if (b > hi) hi = b;
  }
  TEST_ASSERT_TRUE(hi > lo * 3);   // clearly pulses
  TEST_ASSERT_TRUE(lo > 0);        // but never goes fully dark
  TEST_ASSERT_TRUE(ledColour(in(true, false, false), 0, 3) == ledColour(in(true, false, false), kLedPulseMs, 3));  // periodic
}

void test_pulsing_blue_ble_without_bridge() {
  int lo = 100000, hi = 0;
  for (uint32_t t = 0; t < kLedPulseMs; t += 10) {
    LedRgb c = ledColour(in(true, false, true, true, 4), t, 3);
    TEST_ASSERT_EQUAL(0, c.r);
    TEST_ASSERT_EQUAL(0, c.g);
    if (c.b < lo) lo = c.b;
    if (c.b > hi) hi = c.b;
  }
  TEST_ASSERT_TRUE(hi > lo * 3);
  TEST_ASSERT_TRUE(lo > 0);
}

void test_blue_rest_is_solid() {
  LedRgb ref = ledColour(in(true, true, true, true, 0), 0, 2);
  TEST_ASSERT_TRUE(ref.b > 0);
  TEST_ASSERT_EQUAL(0, ref.r);
  TEST_ASSERT_EQUAL(0, ref.g);
  for (uint32_t t = 0; t < 7000; t += 13) TEST_ASSERT_TRUE(ledColour(in(true, true, true, true, 0), t, 2) == ref);
  // Connected but no data yet: shown like rest, not as a zone.
  for (uint32_t t = 0; t < 7000; t += 13) TEST_ASSERT_TRUE(ledColour(in(true, true, true, false, 5), t, 2) == ref);
}

// Count the separate off-flashes in one cycle of the pattern.
static int countFlashes(int zone) {
  int flashes = 0;
  bool wasOff = false;
  for (uint32_t t = 0; t < kLedZoneCycleMs; t += 5) {
    bool off = brightness(ledColour(in(true, true, true, true, zone), t, 2)) == 0;
    if (off && !wasOff) flashes++;
    wasOff = off;
  }
  return flashes;
}

void test_zone_n_has_n_flashes_in_the_same_cycle() {
  for (int z = 1; z <= 5; z++) {
    TEST_ASSERT_EQUAL_MESSAGE(z, countFlashes(z), "flash count");
    // The pattern repeats exactly every kLedZoneCycleMs, for every zone.
    for (uint32_t t = 0; t < kLedZoneCycleMs; t += 25)
      TEST_ASSERT_TRUE(ledColour(in(true, true, true, true, z), t, 2) == ledColour(in(true, true, true, true, z), t + kLedZoneCycleMs, 2));
  }
  TEST_ASSERT_EQUAL(0, countFlashes(0));
}

void test_zone_pattern_ends_solid_and_fits_the_cycle() {
  // Even the busiest zone leaves the end of the cycle solid, so the repeat is visible.
  TEST_ASSERT_TRUE(5 * kLedFlashStepMs < kLedZoneCycleMs);
  for (uint32_t t = 5 * kLedFlashStepMs; t < kLedZoneCycleMs; t += 10)
    TEST_ASSERT_TRUE(brightness(ledColour(in(true, true, true, true, 5), t, 2)) > 0);
}

void test_levels() {
  LedInputs i = in(true, true, false);
  TEST_ASSERT_EQUAL(0, brightness(ledColour(i, 0, 0)));  // off
  int d = brightness(ledColour(i, 0, 1)), n = brightness(ledColour(i, 0, 2)), b = brightness(ledColour(i, 0, 3));
  TEST_ASSERT_TRUE(d > 0 && d < n && n < b);
  TEST_ASSERT_EQUAL(0, brightness(ledColour(in(false, false, false), 0, 0)));  // off also silences red
  TEST_ASSERT_TRUE(brightness(ledColour(i, 0, 99)) == b);                      // out of range is clamped
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_red_without_wifi);
  RUN_TEST(test_solid_amber_bridge_ok_no_ble);
  RUN_TEST(test_pulsing_amber_searching_for_bridge);
  RUN_TEST(test_pulsing_blue_ble_without_bridge);
  RUN_TEST(test_blue_rest_is_solid);
  RUN_TEST(test_zone_n_has_n_flashes_in_the_same_cycle);
  RUN_TEST(test_zone_pattern_ends_solid_and_fits_the_cycle);
  RUN_TEST(test_levels);
  return UNITY_END();
}
