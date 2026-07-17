#pragma once

#include <FastLED.h>

#include "display/Layout.h"

namespace wortuhr {

struct FrameBuffer {
  CRGB pixels[layout::LedCount];

  void clear(const CRGB &color = CRGB::Black);
  void setLed(uint8_t led, const CRGB &color);
  void setPixel(uint8_t x, uint8_t y, const CRGB &color);
  void drawWord(WordId word, const CRGB &color);
  void drawRows(const uint16_t rows[layout::Height], const CRGB &color);
};

CRGB colorFromRgb(uint32_t color);
uint32_t colorToRgb(const CRGB &color);

}  // namespace wortuhr

