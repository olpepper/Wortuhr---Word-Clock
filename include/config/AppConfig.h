#pragma once

#include <cstddef>
#include <cstdint>

#include "core/ClockPhrase.h"
#include "display/Layout.h"

namespace wortuhr {

constexpr uint16_t CurrentConfigVersion = 2;
constexpr uint16_t CurrentAnimationVersion = 1;
constexpr uint8_t MaxCustomFrames = 8;

struct AppConfig {
  uint16_t version;
  uint8_t dayBrightness;
  uint8_t nightBrightness;
  uint8_t nightStartHour;
  uint8_t nightEndHour;
  uint32_t wordColor;
  Dialect dialect;
  uint16_t transitionMs;
  uint16_t maxCurrentMa;
  bool ntpEnabled;
  bool startupAnimation;
  bool hourlyEffect;
  uint16_t setupApTimeoutSeconds;
  char hostname[32];
  char wifiSsid[33];
  char wifiPassword[65];
  char setupApPassword[65];
  char timezone[64];
  char hourlyEffectId[16];
};

struct CustomAnimation {
  uint16_t version;
  char name[24];
  uint8_t frameCount;
  uint16_t frameDurationMs;
  uint8_t loops;
  uint32_t color;
  uint16_t rows[MaxCustomFrames][layout::Height];
};

void setDefaultConfig(AppConfig &config);
void validateConfig(AppConfig &config);
void setDefaultCustomAnimation(CustomAnimation &animation);
bool isNightHour(uint8_t hour, const AppConfig &config);
uint8_t brightnessForHour(uint8_t hour, const AppConfig &config);

}  // namespace wortuhr

