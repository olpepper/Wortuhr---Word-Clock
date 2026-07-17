#pragma once

#include <cstdint>

#include "core/ClockPhrase.h"

namespace wortuhr {
namespace layout {

constexpr uint8_t Width = 11;
constexpr uint8_t Height = 10;
constexpr uint8_t MatrixLedCount = Width * Height;
constexpr uint8_t MinuteDotCount = 4;
constexpr uint8_t LedCount = MatrixLedCount + MinuteDotCount;
constexpr uint8_t DataPin = 5;

struct WordSpan {
  uint8_t x;
  uint8_t y;
  uint8_t length;
};

uint8_t xyToLed(uint8_t x, uint8_t y);
uint8_t minuteDotToLed(uint8_t dot);
WordSpan wordSpan(WordId word);

}  // namespace layout
}  // namespace wortuhr

