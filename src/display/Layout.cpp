#include "display/Layout.h"

namespace wortuhr {
namespace layout {

uint8_t xyToLed(uint8_t x, uint8_t y) {
  if (x >= Width || y >= Height) {
    return LedCount;
  }

  const uint8_t rowStart = y * Width;
  return (y % 2 == 0) ? rowStart + x : rowStart + (Width - 1 - x);
}

uint8_t minuteDotToLed(uint8_t dot) {
  return dot < MinuteDotCount ? MatrixLedCount + dot : LedCount;
}

WordSpan wordSpan(WordId word) {
  switch (word) {
    case WordId::Es: return {0, 0, 2};
    case WordId::Ist: return {3, 0, 3};
    case WordId::MinuteFive: return {7, 0, 4};
    case WordId::MinuteTen: return {0, 1, 4};
    case WordId::Twenty: return {4, 1, 7};
    case WordId::Quarter: return {4, 2, 7};
    case WordId::ThreeQuarter: return {0, 2, 11};
    case WordId::Before: return {0, 3, 3};
    case WordId::Wifi: return {3, 3, 4};
    case WordId::After: return {7, 3, 4};
    case WordId::Half: return {0, 4, 4};
    case WordId::Eleven: return {5, 4, 3};
    case WordId::Five: return {7, 4, 4};
    case WordId::One: return {0, 5, 4};
    case WordId::OneExact: return {0, 5, 3};
    case WordId::Two: return {7, 5, 4};
    case WordId::Three: return {0, 6, 4};
    case WordId::Four: return {7, 6, 4};
    case WordId::Six: return {0, 7, 5};
    case WordId::Eight: return {7, 7, 4};
    case WordId::Seven: return {0, 8, 6};
    case WordId::Twelve: return {6, 8, 5};
    case WordId::Nine: return {3, 9, 4};
    case WordId::Ten: return {0, 9, 4};
    case WordId::Clock: return {8, 9, 3};
    default: return {0, 0, 0};
  }
}

}  // namespace layout
}  // namespace wortuhr
