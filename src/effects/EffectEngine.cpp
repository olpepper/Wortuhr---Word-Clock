#include "effects/EffectEngine.h"

#include <Arduino.h>
#include <cstring>

#include "display/FrameBuffer.h"

namespace wortuhr {

struct EffectEngine::BuiltinAnimation {
  const char *id;
  const char *label;
  uint8_t frameCount;
  const char *const *rows;
};

namespace {

const char *const HeartRows[] = {
    "00000000000", "00011011000", "00111111100", "01111111110", "01111111110",
    "00111111100", "00011111000", "00001110000", "00000100000", "00000000000",
    "00000000000", "00110001100", "01111011110", "11111111111", "11111111111",
    "01111111110", "00111111100", "00011111000", "00001110000", "00000100000",
};

const char *const RunnerRows[] = {
    "00000100000", "00000100000", "00001110000", "00010100100", "00000100000",
    "00001010000", "00010001000", "00000000000", "00000000000", "00000000000",
    "00001000000", "00001000000", "00011100000", "00101000000", "00001000000",
    "00010100000", "00100010000", "00000000000", "00000000000", "00000000000",
    "00010000000", "00010000000", "00111000000", "00010100000", "00010000000",
    "00101000000", "01000100000", "00000000000", "00000000000", "00000000000",
    "00100000000", "00100000000", "01110000000", "10100000000", "00100000000",
    "01010000000", "10001000000", "00000000000", "00000000000", "00000000000",
};

const char *const SmileRows[] = {
    "00111111100", "01000000010", "10010001001", "10010001001", "10000000001",
    "10100000101", "10010001001", "01001110010", "00100000100", "00011111000",
};

const char *const SunRows[] = {
    "00100100100", "00010101000", "10001110001", "01011111010", "00111111100",
    "01011111010", "10001110001", "00010101000", "00100100100", "00000000000",
    "00010101000", "10001010001", "01011111010", "00111111100", "11111111111",
    "00111111100", "01011111010", "10001010001", "00010101000", "00000000000",
};

const char *const MoonRows[] = {
    "00001110000", "00011110000", "00111100000", "01111000000", "01111000000",
    "01111000000", "00111100000", "00011110000", "00001110000", "00000000000",
};

const char *const HourglassRows[] = {
    "00111111100", "00100000100", "00010001000", "00001010000", "00000100000",
    "00001010000", "00010001000", "00100000100", "00111111100", "00000000000",
    "00111111100", "00100000100", "00010001000", "00001110000", "00000100000",
    "00001110000", "00011111000", "00111111100", "00111111100", "00000000000",
};

const char *const BellRows[] = {
    "00000100000", "00001110000", "00011111000", "00011111000", "00111111100",
    "00111111100", "01111111110", "00000100000", "00001010000", "00000000000",
    "00000000000", "00000100000", "00001110000", "00011111000", "00111111100",
    "01111111110", "11111111111", "00000100000", "00001010000", "00000000000",
};

const char *const StartupRows[] = {
    "00000000000", "00000000000", "00000000000", "00000100000", "00001110000",
    "00000100000", "00000000000", "00000000000", "00000000000", "00000000000",
    "00000000000", "00000000000", "00001110000", "00010001000", "00100000100",
    "00010001000", "00001110000", "00000000000", "00000000000", "00000000000",
    "00000000000", "00011111000", "00100000100", "01000000010", "10000000001",
    "01000000010", "00100000100", "00011111000", "00000000000", "00000000000",
    "11111111111", "10000000001", "10000000001", "10000000001", "10000000001",
    "10000000001", "10000000001", "10000000001", "10000000001", "11111111111",
};

const EffectEngine::BuiltinAnimation Builtins[] = {
    {"heart", "Herz", 2, HeartRows},
    {"runner", "Laufendes Männchen", 4, RunnerRows},
    {"smile", "Smiley", 1, SmileRows},
    {"sun", "Sonne", 2, SunRows},
    {"moon", "Mond", 1, MoonRows},
    {"hourglass", "Sanduhr", 2, HourglassRows},
    {"bell", "Glocke", 2, BellRows},
    {"startup", "Startsequenz", 4, StartupRows},
};

constexpr size_t BuiltinCount = sizeof(Builtins) / sizeof(Builtins[0]);

}  // namespace

EffectEngine::EffectEngine(DisplayEngine &display) : display_(display) {}

void EffectEngine::loop(uint32_t nowMs) {
  if (state_ == State::Idle) return;

  if (state_ == State::Timer && static_cast<int32_t>(nowMs - timerEndsAt_) >= 0) {
    playBuiltin("bell", 0xFFB000, 220, 6);
    return;
  }

  if (static_cast<int32_t>(nowMs - nextFrameAt_) >= 0) advance(nowMs);
}

bool EffectEngine::playBuiltin(const char *id, uint32_t color, uint16_t frameDurationMs, uint8_t loops) {
  const BuiltinAnimation *animation = findBuiltin(id);
  if (animation == nullptr) return false;

  builtin_ = animation;
  state_ = State::Builtin;
  color_ = colorFromRgb(color);
  frameIndex_ = 0;
  completedLoops_ = 0;
  requestedLoops_ = loops;
  frameDurationMs_ = constrain(frameDurationMs, 80, 5000);
  nextFrameAt_ = millis() + frameDurationMs_;
  strncpy(sceneName_, animation->label, sizeof(sceneName_) - 1);
  sceneName_[sizeof(sceneName_) - 1] = '\0';
  renderFrame(0, 120);
  return true;
}

void EffectEngine::playCustom(const CustomAnimation &animation, uint8_t loopsOverride) {
  custom_ = animation;
  state_ = State::Custom;
  builtin_ = nullptr;
  color_ = colorFromRgb(animation.color);
  frameIndex_ = 0;
  completedLoops_ = 0;
  requestedLoops_ = loopsOverride == 0 ? animation.loops : loopsOverride;
  frameDurationMs_ = constrain(animation.frameDurationMs, 80, 5000);
  nextFrameAt_ = millis() + frameDurationMs_;
  strncpy(sceneName_, animation.name, sizeof(sceneName_) - 1);
  sceneName_[sizeof(sceneName_) - 1] = '\0';
  renderFrame(0, 120);
}

void EffectEngine::startTimer(uint32_t seconds, uint32_t color) {
  const BuiltinAnimation *animation = findBuiltin("hourglass");
  if (animation == nullptr) return;

  builtin_ = animation;
  state_ = State::Timer;
  color_ = colorFromRgb(color);
  frameIndex_ = 0;
  completedLoops_ = 0;
  requestedLoops_ = 0;
  frameDurationMs_ = 600;
  timerEndsAt_ = millis() + seconds * 1000UL;
  nextFrameAt_ = millis() + frameDurationMs_;
  strncpy(sceneName_, "Timer", sizeof(sceneName_) - 1);
  renderFrame(0, 120);
}

void EffectEngine::stop() {
  if (state_ == State::Idle) return;
  state_ = State::Idle;
  builtin_ = nullptr;
  timerEndsAt_ = 0;
  strncpy(sceneName_, "Uhr", sizeof(sceneName_) - 1);
  clockRefreshRequested_ = true;
}

bool EffectEngine::active() const {
  return state_ != State::Idle;
}

bool EffectEngine::consumeClockRefresh() {
  const bool requested = clockRefreshRequested_;
  clockRefreshRequested_ = false;
  return requested;
}

const char *EffectEngine::sceneName() const {
  return sceneName_;
}

uint32_t EffectEngine::timerRemainingSeconds(uint32_t nowMs) const {
  if (state_ != State::Timer || static_cast<int32_t>(timerEndsAt_ - nowMs) <= 0) return 0;
  return (timerEndsAt_ - nowMs + 999) / 1000;
}

size_t EffectEngine::builtinCount() {
  return BuiltinCount;
}

const char *EffectEngine::builtinId(size_t index) {
  return index < BuiltinCount ? Builtins[index].id : "";
}

const char *EffectEngine::builtinLabel(size_t index) {
  return index < BuiltinCount ? Builtins[index].label : "";
}

const EffectEngine::BuiltinAnimation *EffectEngine::findBuiltin(const char *id) {
  for (const BuiltinAnimation &animation : Builtins) {
    if (strcmp(animation.id, id) == 0) return &animation;
  }
  return nullptr;
}

void EffectEngine::renderFrame(uint8_t frameIndex, uint16_t transitionMs) {
  FrameBuffer frame;
  frame.clear();

  if (state_ == State::Custom) {
    frame.drawRows(custom_.rows[frameIndex], color_);
  } else if (builtin_ != nullptr) {
    uint16_t rows[layout::Height] = {};
    for (uint8_t y = 0; y < layout::Height; ++y) {
      const char *row = builtin_->rows[frameIndex * layout::Height + y];
      for (uint8_t x = 0; x < layout::Width; ++x) {
        if (row[x] == '1') rows[y] |= 1U << x;
      }
    }
    frame.drawRows(rows, color_);
  }

  display_.showFrame(frame, transitionMs);
}

void EffectEngine::advance(uint32_t nowMs) {
  const uint8_t frameCount = state_ == State::Custom ? custom_.frameCount : builtin_->frameCount;
  ++frameIndex_;

  if (frameIndex_ >= frameCount) {
    frameIndex_ = 0;
    ++completedLoops_;
    if (requestedLoops_ > 0 && completedLoops_ >= requestedLoops_) {
      state_ = State::Idle;
      builtin_ = nullptr;
      strncpy(sceneName_, "Uhr", sizeof(sceneName_) - 1);
      clockRefreshRequested_ = true;
      return;
    }
  }

  renderFrame(frameIndex_);
  nextFrameAt_ = nowMs + frameDurationMs_;
}

}  // namespace wortuhr
