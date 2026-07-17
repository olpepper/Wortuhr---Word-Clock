#pragma once

#include "core/ClockPhrase.h"
#include "display/FrameBuffer.h"

namespace wortuhr {

class ClockRenderer {
 public:
  static FrameBuffer render(const ClockPhrase &phrase, const CRGB &color);
};

}  // namespace wortuhr

