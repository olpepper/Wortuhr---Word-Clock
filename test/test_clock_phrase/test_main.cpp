#include <unity.h>

#include "core/ClockPhrase.h"
#include "display/Layout.h"

using namespace wortuhr;
void setUp() {}
void tearDown() {}


void test_layout_maps_every_matrix_position_once() {
  bool seen[layout::MatrixLedCount] = {};

  for (uint8_t y = 0; y < layout::Height; ++y) {
    for (uint8_t x = 0; x < layout::Width; ++x) {
      const uint8_t led = layout::xyToLed(x, y);
      TEST_ASSERT_LESS_THAN(layout::MatrixLedCount, led);
      TEST_ASSERT_FALSE(seen[led]);
      seen[led] = true;
    }
  }

  for (bool value : seen) {
    TEST_ASSERT_TRUE(value);
  }
}

void test_exact_one_uses_ein_uhr() {
  const ClockPhrase phrase = buildClockPhrase(1, 0, Dialect::West);

  TEST_ASSERT_TRUE(phrase.contains(WordId::OneExact));
  TEST_ASSERT_FALSE(phrase.contains(WordId::One));
  TEST_ASSERT_TRUE(phrase.contains(WordId::Clock));
}

void test_western_quarter_past_one() {
  const ClockPhrase phrase = buildClockPhrase(13, 15, Dialect::West);

  TEST_ASSERT_TRUE(phrase.contains(WordId::Quarter));
  TEST_ASSERT_TRUE(phrase.contains(WordId::After));
  TEST_ASSERT_TRUE(phrase.contains(WordId::One));
}

void test_eastern_quarter_two() {
  const ClockPhrase phrase = buildClockPhrase(13, 15, Dialect::East);

  TEST_ASSERT_TRUE(phrase.contains(WordId::Quarter));
  TEST_ASSERT_FALSE(phrase.contains(WordId::After));
  TEST_ASSERT_TRUE(phrase.contains(WordId::Two));
}

void test_eastern_three_quarter_two() {
  const ClockPhrase phrase = buildClockPhrase(13, 45, Dialect::East);

  TEST_ASSERT_TRUE(phrase.contains(WordId::ThreeQuarter));
  TEST_ASSERT_TRUE(phrase.contains(WordId::Two));
}

void test_every_minute_builds_a_valid_phrase() {
  for (uint8_t dialectValue = 0; dialectValue < 2; ++dialectValue) {
    const Dialect dialect = static_cast<Dialect>(dialectValue);
    for (uint8_t hour = 0; hour < 24; ++hour) {
      for (uint8_t minute = 0; minute < 60; ++minute) {
        const ClockPhrase phrase = buildClockPhrase(hour, minute, dialect);
        TEST_ASSERT_TRUE(phrase.contains(WordId::Es));
        TEST_ASSERT_TRUE(phrase.contains(WordId::Ist));
        TEST_ASSERT_LESS_OR_EQUAL_UINT8(4, phrase.minuteDots);
        TEST_ASSERT_NOT_EQUAL_UINT32(0, phrase.words);
      }
    }
  }
}

int main(int argc, char **argv) {
  UNITY_BEGIN();
  RUN_TEST(test_layout_maps_every_matrix_position_once);
  RUN_TEST(test_exact_one_uses_ein_uhr);
  RUN_TEST(test_western_quarter_past_one);
  RUN_TEST(test_eastern_quarter_two);
  RUN_TEST(test_eastern_three_quarter_two);
  RUN_TEST(test_every_minute_builds_a_valid_phrase);
  return UNITY_END();
}
