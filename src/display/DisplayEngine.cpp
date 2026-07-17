#include "display/DisplayEngine.h"

#include <cstring>

namespace wortuhr {

void DisplayEngine::begin(uint16_t maxCurrentMa) {
  FastLED.addLeds<WS2812B, layout::DataPin, GRB>(leds_, layout::LedCount)
      .setCorrection(TypicalLEDStrip);
  current_.clear();
  source_.clear();
  target_.clear();
  fill_solid(leds_, layout::LedCount, CRGB::Black);
  setPowerLimit(maxCurrentMa);
  setBrightnessPercent(brightnessPercent_);
  FastLED.show();
}

void DisplayEngine::loop(uint32_t nowMs) {
  updateTransition(nowMs);

  if (networkVisual_ == NetworkVisual::SetupWaiting && nowMs - lastOverlayFrameAt_ >= 40) {
    lastOverlayFrameAt_ = nowMs;
    dirty_ = true;
  }

  if (!dirty_) return;
  renderOutput(nowMs);
  FastLED.show();
  dirty_ = false;
}

void DisplayEngine::showFrame(const FrameBuffer &frame, uint16_t transitionMs) {
  const uint32_t nowMs = millis();
  updateTransition(nowMs);
  source_ = current_;
  target_ = frame;
  transitionStartedAt_ = nowMs;
  transitionDurationMs_ = transitionMs;
  transitioning_ = transitionMs > 0;

  if (!transitioning_) current_ = target_;
  dirty_ = true;
}

void DisplayEngine::setBrightnessPercent(uint8_t percent) {
  if (percent > 100) percent = 100;
  if (brightnessPercent_ == percent && !dirty_) return;
  brightnessPercent_ = percent;
  FastLED.setBrightness(static_cast<uint8_t>((static_cast<uint16_t>(percent) * 255) / 100));
  dirty_ = true;
}

void DisplayEngine::setPowerLimit(uint16_t maxCurrentMa) {
  if (maxCurrentMa < 250) maxCurrentMa = 250;
  FastLED.setMaxPowerInVoltsAndMilliamps(5, maxCurrentMa);
  dirty_ = true;
}

void DisplayEngine::setNetworkVisual(NetworkVisual visual) {
  if (networkVisual_ == visual) return;
  networkVisual_ = visual;
  dirty_ = true;
}

void DisplayEngine::activeRows(char rows[layout::Height][layout::Width + 1]) const {
  for (uint8_t y = 0; y < layout::Height; ++y) {
    for (uint8_t x = 0; x < layout::Width; ++x) {
      const CRGB &pixel = leds_[layout::xyToLed(x, y)];
      rows[y][x] = (pixel.r > 8 || pixel.g > 8 || pixel.b > 8) ? '1' : '0';
    }
    rows[y][layout::Width] = '\0';
  }
}

uint8_t DisplayEngine::brightnessPercent() const {
  return brightnessPercent_;
}

void DisplayEngine::updateTransition(uint32_t nowMs) {
  if (!transitioning_) return;

  const uint32_t elapsed = nowMs - transitionStartedAt_;
  if (elapsed >= transitionDurationMs_) {
    current_ = target_;
    transitioning_ = false;
    dirty_ = true;
    return;
  }

  const uint8_t amount = static_cast<uint8_t>((elapsed * 255UL) / transitionDurationMs_);
  for (uint8_t led = 0; led < layout::LedCount; ++led) {
    current_.pixels[led] = blend(source_.pixels[led], target_.pixels[led], amount);
  }
  dirty_ = true;
}

void DisplayEngine::renderOutput(uint32_t nowMs) {
  memcpy(leds_, current_.pixels, sizeof(leds_));
  if (networkVisual_ == NetworkVisual::Off) return;

  CRGB color(0, 120, 255);
  if (networkVisual_ == NetworkVisual::SetupWaiting) {
    const uint16_t phase = (nowMs / 5) % 360;
    const uint8_t value = phase < 180 ? 20 + phase : 200 - (phase - 180);
    color = CRGB(0, 0, value);
  }

  const layout::WordSpan span = layout::wordSpan(WordId::Wifi);
  for (uint8_t offset = 0; offset < span.length; ++offset) {
    leds_[layout::xyToLed(span.x + offset, span.y)] = color;
  }
}

}  // namespace wortuhr
