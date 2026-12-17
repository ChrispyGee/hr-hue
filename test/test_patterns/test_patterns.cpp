#include <unity.h>
#include "patterns.h"
#include "zones.h"

void setUp() {}
void tearDown() {}

void test_gradient_endpoints_and_mid() {
  uint32_t pal[2] = {0x000000, 0xfefefe}, o[3];
  buildPattern(PAT_GRADIENT, pal, 2, 3, 0, o);
  TEST_ASSERT_EQUAL_HEX32(0x000000, o[0]);
  TEST_ASSERT_EQUAL_HEX32(0x7f7f7f, o[1]);
  TEST_ASSERT_EQUAL_HEX32(0xfefefe, o[2]);
}
void test_solid_reverse_mirror() {
  uint32_t pal[3] = {0xff0000, 0x00ff00, 0x0000ff}, o[5];
  buildPattern(PAT_SOLID, pal, 3, 5, 0, o);
  for (int i = 0; i < 5; i++) TEST_ASSERT_EQUAL_HEX32(0xff0000, o[i]);
  buildPattern(PAT_REVERSE, pal, 3, 5, 0, o);
  TEST_ASSERT_EQUAL_HEX32(0x0000ff, o[0]);
  TEST_ASSERT_EQUAL_HEX32(0xff0000, o[4]);
  buildPattern(PAT_MIRROR, pal, 3, 5, 0, o);
  TEST_ASSERT_EQUAL_HEX32(0xff0000, o[0]);
  TEST_ASSERT_EQUAL_HEX32(0x0000ff, o[2]);
  TEST_ASSERT_EQUAL_HEX32(0xff0000, o[4]);
}
void test_bands() {
  uint32_t pal[2] = {0x111111, 0x999999}, o[4];
  buildPattern(PAT_BANDS, pal, 2, 4, 0, o);
  TEST_ASSERT_EQUAL_HEX32(0x111111, o[0]);
  TEST_ASSERT_EQUAL_HEX32(0x111111, o[1]);
  TEST_ASSERT_EQUAL_HEX32(0x999999, o[2]);
  TEST_ASSERT_EQUAL_HEX32(0x999999, o[3]);
}
void test_level_bar() {
  uint32_t pal[1] = {0xff0000}, o[4];
  buildPattern(PAT_LEVEL, pal, 1, 4, 0.5f, o);
  TEST_ASSERT_EQUAL_HEX32(0xff0000, o[0]);
  TEST_ASSERT_EQUAL_HEX32(0xff0000, o[1]);
  TEST_ASSERT_TRUE(o[2] < 0x300000);
  buildPattern(PAT_LEVEL, pal, 1, 4, 0.0f, o);   // always at least one lit
  TEST_ASSERT_EQUAL_HEX32(0xff0000, o[0]);
  TEST_ASSERT_TRUE(o[1] < 0x300000);
}
void test_names() {
  TEST_ASSERT_EQUAL(PAT_MIRROR, patternFromName("mirror"));
  TEST_ASSERT_EQUAL(PAT_GRADIENT, patternFromName("nonsense"));
}
void test_zone_level() {
  ZoneTracker t; ZoneParams p; t.configure(p);   // thresholds 95,114,133,152,171
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, t.level(2, 114));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.4737f, t.level(2, 123));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, t.level(2, 140));
}

void test_single_point_and_single_colour() {
  uint32_t pal[1] = {0x123456}, o[5];
  for (int pat = 0; pat < PAT_COUNT; pat++) {
    buildPattern(pat, pal, 1, 5, 0.6f, o);
    for (int i = 0; i < 5; i++) {
      if (pat == PAT_LEVEL && i >= 3) continue;   // dimmed part of the bar
      TEST_ASSERT_EQUAL_HEX32(0x123456, o[i]);
    }
  }
  uint32_t one[1];
  buildPattern(PAT_GRADIENT, pal, 1, 1, 0, one);
  TEST_ASSERT_EQUAL_HEX32(0x123456, one[0]);
}
void test_mirror_is_symmetric_even_points() {
  uint32_t pal[3] = {0xff0000, 0x00ff00, 0x0000ff}, o[4];
  buildPattern(PAT_MIRROR, pal, 3, 4, 0, o);
  TEST_ASSERT_EQUAL_HEX32(o[0], o[3]);
  TEST_ASSERT_EQUAL_HEX32(o[1], o[2]);
}
void test_level_full_lights_everything() {
  uint32_t pal[2] = {0x00ff00, 0xff0000}, o[5];
  buildPattern(PAT_LEVEL, pal, 2, 5, 1.0f, o);
  TEST_ASSERT_EQUAL_HEX32(0x00ff00, o[0]);
  TEST_ASSERT_EQUAL_HEX32(0xff0000, o[4]);
}
void test_name_roundtrip() {
  for (int i = 0; i < PAT_COUNT; i++) TEST_ASSERT_EQUAL(i, patternFromName(patternName(i)));
  TEST_ASSERT_EQUAL(PAT_GRADIENT, patternFromName(nullptr));
}
void test_mix_and_scale() {
  TEST_ASSERT_EQUAL_HEX32(0x808080, mixRgb(0x000000, 0xffffff, 0.5f));
  TEST_ASSERT_EQUAL_HEX32(0x000000, scaleRgb(0xffffff, 0.0f));
  TEST_ASSERT_EQUAL_HEX32(0x808080, scaleRgb(0xffffff, 0.5f));
}
void test_level_clamps() {
  ZoneTracker t; ZoneParams p; t.configure(p);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, t.level(3, 10));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, t.level(3, 250));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, t.level(5, 190));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_gradient_endpoints_and_mid);
  RUN_TEST(test_solid_reverse_mirror);
  RUN_TEST(test_bands);
  RUN_TEST(test_level_bar);
  RUN_TEST(test_names);
  RUN_TEST(test_zone_level);
  RUN_TEST(test_single_point_and_single_colour);
  RUN_TEST(test_mirror_is_symmetric_even_points);
  RUN_TEST(test_level_full_lights_everything);
  RUN_TEST(test_name_roundtrip);
  RUN_TEST(test_mix_and_scale);
  RUN_TEST(test_level_clamps);
  return UNITY_END();
}
