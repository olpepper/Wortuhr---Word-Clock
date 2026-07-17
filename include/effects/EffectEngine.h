#pragma once

#include <cstddef>
#include <cstdint>

#include "config/AppConfig.h"
#include "display/DisplayEngine.h"

namespace wortuhr {

class EffectEngine {
 public:
  explicit EffectEngine(DisplayEngine &display);

  void loop(uint32_t nowMs);
  bool playBuiltin(const char *id, uint32_t color, uint16_t frameDurationMs, uint8_t loops);
  void playCustom(const CustomAnimation &animation, uint8_t loopsOverride = 0);
  void startTimer(uint32_t seconds, uint32_t color);
  void stop();

  bool active() const;
  bool consumeClockRefresh();
  const char *sceneName() const;
  uint32_t timerRemainingSeconds(uint32_t nowMs) const;

  static size_t builtinCount();
  static const char *builtinId(size_t index);
  static const char *builtinLabel(size_t index);

 public:
  struct BuiltinAnimation;

 private:
  enum class State : uint8_t {
    Idle,
    Builtin,
    Custom,
    Timer,
  };

  static const BuiltinAnimation *findBuiltin(const char *id);
  void renderFrame(uint8_t frameIndex, uint16_t transitionMs = 0);
  void advance(uint32_t nowMs);

  DisplayEngine &display_;
  State state_ = State::Idle;
  const BuiltinAnimation *builtin_ = nullptr;
  CustomAnimation custom_{};
  CRGB color_ = CRGB::White;
  uint8_t frameIndex_ = 0;
  uint8_t completedLoops_ = 0;
  uint8_t requestedLoops_ = 1;
  uint16_t frameDurationMs_ = 400;
  uint32_t nextFrameAt_ = 0;
  uint32_t timerEndsAt_ = 0;
  bool clockRefreshRequested_ = false;
  char sceneName_[24] = "Uhr";
};

}  // namespace wortuhr

