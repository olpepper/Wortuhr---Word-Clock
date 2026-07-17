#include "display/ClockRenderer.h"

namespace wortuhr {

FrameBuffer ClockRenderer::render(const ClockPhrase &phrase, const CRGB &color) {
  FrameBuffer frame;
  frame.clear();

  for (uint8_t value = 0; value < static_cast<uint8_t>(WordId::Count); ++value) {
    const WordId word = static_cast<WordId>(value);
    if (phrase.contains(word)) frame.drawWord(word, color);
  }

  for (uint8_t dot = 0; dot < layout::MinuteDotCount; ++dot) {
    frame.setLed(layout::minuteDotToLed(dot), dot < phrase.minuteDots ? color : CRGB::Black);
  }

  return frame;
}

}  // namespace wortuhr

