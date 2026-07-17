#include "config/AppConfig.h"

#include <cstring>

namespace wortuhr {

namespace {

template <typename T>
T clampValue(T value, T minimum, T maximum) {
  if (value < minimum) return minimum;
  if (value > maximum) return maximum;
  return value;
}

void terminateStrings(AppConfig &config) {
  config.hostname[sizeof(config.hostname) - 1] = '\0';
  config.wifiSsid[sizeof(config.wifiSsid) - 1] = '\0';
  config.wifiPassword[sizeof(config.wifiPassword) - 1] = '\0';
  config.setupApPassword[sizeof(config.setupApPassword) - 1] = '\0';
  config.timezone[sizeof(config.timezone) - 1] = '\0';
  config.hourlyEffectId[sizeof(config.hourlyEffectId) - 1] = '\0';
}

}  // namespace

void setDefaultConfig(AppConfig &config) {
  memset(&config, 0, sizeof(config));
  config.version = CurrentConfigVersion;
  config.dayBrightness = 80;
  config.nightBrightness = 20;
  config.nightStartHour = 22;
  config.nightEndHour = 6;
  config.wordColor = 0xFFE1C8;
  config.dialect = Dialect::West;
  config.transitionMs = 700;
  config.maxCurrentMa = 2500;
  config.ntpEnabled = true;
  config.startupAnimation = true;
  config.hourlyEffect = false;
  config.setupApTimeoutSeconds = 300;
  strncpy(config.hostname, "wortuhr", sizeof(config.hostname) - 1);
  strncpy(config.setupApPassword, "wortuhr-setup", sizeof(config.setupApPassword) - 1);
  strncpy(config.timezone, "CET-1CEST,M3.5.0/2,M10.5.0/3", sizeof(config.timezone) - 1);
  strncpy(config.hourlyEffectId, "heart", sizeof(config.hourlyEffectId) - 1);
}

void validateConfig(AppConfig &config) {
  config.version = CurrentConfigVersion;
  config.dayBrightness = clampValue<uint8_t>(config.dayBrightness, 0, 100);
  config.nightBrightness = clampValue<uint8_t>(config.nightBrightness, 0, 100);
  config.nightStartHour = clampValue<uint8_t>(config.nightStartHour, 0, 23);
  config.nightEndHour = clampValue<uint8_t>(config.nightEndHour, 0, 23);
  config.transitionMs = clampValue<uint16_t>(config.transitionMs, 0, 5000);
  config.maxCurrentMa = clampValue<uint16_t>(config.maxCurrentMa, 250, 10000);
  config.setupApTimeoutSeconds = clampValue<uint16_t>(config.setupApTimeoutSeconds, 60, 3600);
  if (config.dialect != Dialect::West && config.dialect != Dialect::East) {
    config.dialect = Dialect::West;
  }
  terminateStrings(config);
  if (config.hostname[0] == '\0') {
    strncpy(config.hostname, "wortuhr", sizeof(config.hostname) - 1);
  }
  if (config.timezone[0] == '\0') {
    strncpy(config.timezone, "CET-1CEST,M3.5.0/2,M10.5.0/3", sizeof(config.timezone) - 1);
  }
  if (config.hourlyEffectId[0] == '\0') {
    strncpy(config.hourlyEffectId, "heart", sizeof(config.hourlyEffectId) - 1);
  }
}

void setDefaultCustomAnimation(CustomAnimation &animation) {
  memset(&animation, 0, sizeof(animation));
  animation.version = CurrentAnimationVersion;
  strncpy(animation.name, "Eigenes Symbol", sizeof(animation.name) - 1);
  animation.frameCount = 1;
  animation.frameDurationMs = 400;
  animation.loops = 3;
  animation.color = 0xFF4F81;
}

bool isNightHour(uint8_t hour, const AppConfig &config) {
  if (config.nightStartHour == config.nightEndHour) return false;
  if (config.nightStartHour < config.nightEndHour) {
    return hour >= config.nightStartHour && hour < config.nightEndHour;
  }
  return hour >= config.nightStartHour || hour < config.nightEndHour;
}

uint8_t brightnessForHour(uint8_t hour, const AppConfig &config) {
  return isNightHour(hour, config) ? config.nightBrightness : config.dayBrightness;
}

}  // namespace wortuhr

