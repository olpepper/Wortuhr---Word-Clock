#pragma once

#include <FastLED.h>

#include "display/FrameBuffer.h"

namespace wortuhr {

enum class NetworkVisual : uint8_t {
  Off,
  SetupWaiting,
  SetupConnected,
};

class DisplayEngine {
 public:
  void begin(uint16_t maxCurrentMa);
  void loop(uint32_t nowMs);
  void showFrame(const FrameBuffer &frame, uint16_t transitionMs);
  void setBrightnessPercent(uint8_t percent);
  void setPowerLimit(uint16_t maxCurrentMa);
  void setNetworkVisual(NetworkVisual visual);
  void activeRows(char rows[layout::Height][layout::Width + 1]) const;
  uint8_t brightnessPercent() const;

 private:
  void updateTransition(uint32_t nowMs);
  void renderOutput(uint32_t nowMs);

  CRGB leds_[layout::LedCount];
  FrameBuffer current_;
  FrameBuffer source_;
  FrameBuffer target_;
  uint32_t transitionStartedAt_ = 0;
  uint16_t transitionDurationMs_ = 0;
  uint32_t lastOverlayFrameAt_ = 0;
  uint8_t brightnessPercent_ = 100;
  NetworkVisual networkVisual_ = NetworkVisual::Off;
  bool transitioning_ = false;
  bool dirty_ = true;
};

}  // namespace wortuhr

