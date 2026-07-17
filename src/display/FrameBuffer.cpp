#include "display/FrameBuffer.h"

namespace wortuhr {

void FrameBuffer::clear(const CRGB &color) {
  fill_solid(pixels, layout::LedCount, color);
}

void FrameBuffer::setLed(uint8_t led, const CRGB &color) {
  if (led < layout::LedCount) pixels[led] = color;
}

void FrameBuffer::setPixel(uint8_t x, uint8_t y, const CRGB &color) {
  setLed(layout::xyToLed(x, y), color);
}

void FrameBuffer::drawWord(WordId word, const CRGB &color) {
  const layout::WordSpan span = layout::wordSpan(word);
  for (uint8_t offset = 0; offset < span.length; ++offset) {
    setPixel(span.x + offset, span.y, color);
  }
}

void FrameBuffer::drawRows(const uint16_t rows[layout::Height], const CRGB &color) {
  for (uint8_t y = 0; y < layout::Height; ++y) {
    for (uint8_t x = 0; x < layout::Width; ++x) {
      if ((rows[y] & (1U << x)) != 0) setPixel(x, y, color);
    }
  }
}

CRGB colorFromRgb(uint32_t color) {
  return CRGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

uint32_t colorToRgb(const CRGB &color) {
  return (static_cast<uint32_t>(color.r) << 16) |
         (static_cast<uint32_t>(color.g) << 8) |
         color.b;
}

}  // namespace wortuhr

