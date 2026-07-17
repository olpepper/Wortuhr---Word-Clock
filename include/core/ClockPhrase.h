#pragma once

#include <cstdint>

namespace wortuhr {

enum class Dialect : uint8_t {
  West = 0,
  East = 1,
};

enum class WordId : uint8_t {
  Es,
  Ist,
  MinuteFive,
  MinuteTen,
  Twenty,
  Quarter,
  ThreeQuarter,
  Before,
  After,
  Half,
  One,
  OneExact,
  Two,
  Three,
  Four,
  Five,
  Six,
  Seven,
  Eight,
  Nine,
  Ten,
  Eleven,
  Twelve,
  Clock,
  Wifi,
  Count,
};

struct ClockPhrase {
  uint32_t words = 0;
  uint8_t minuteDots = 0;

  bool contains(WordId word) const;
  void add(WordId word);
};

ClockPhrase buildClockPhrase(uint8_t hour, uint8_t minute, Dialect dialect);

}  // namespace wortuhr

