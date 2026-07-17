#include "config/ConfigStore.h"

#include <Preferences.h>

namespace wortuhr {

namespace {

constexpr const char *Namespace = "wortuhr";

void readString(Preferences &preferences, const char *key, char *target, size_t size) {
  if (preferences.isKey(key)) {
    preferences.getString(key, target, size);
  }
  target[size - 1] = '\0';
}

}  // namespace

bool ConfigStore::load(AppConfig &config) {
  setDefaultConfig(config);

  Preferences preferences;
  if (!preferences.begin(Namespace, true)) return false;

  config.dayBrightness = preferences.getUChar("dayB", config.dayBrightness);
  config.nightBrightness = preferences.getUChar("nightB", config.nightBrightness);
  config.nightStartHour = preferences.getUChar("nightStart", config.nightStartHour);
  config.nightEndHour = preferences.getUChar("nightEnd", config.nightEndHour);
  config.dialect = static_cast<Dialect>(preferences.getUChar("di", static_cast<uint8_t>(config.dialect)));

  if (preferences.isKey("color")) {
    config.wordColor = preferences.getUInt("color", config.wordColor);
  } else {
    const uint8_t red = preferences.getUChar("rc", (config.wordColor >> 16) & 0xFF);
    const uint8_t green = preferences.getUChar("gc", (config.wordColor >> 8) & 0xFF);
    const uint8_t blue = preferences.getUChar("bc", config.wordColor & 0xFF);
    config.wordColor = (static_cast<uint32_t>(red) << 16) |
                       (static_cast<uint32_t>(green) << 8) |
                       blue;
  }

  config.transitionMs = preferences.getUShort("transition", config.transitionMs);
  config.maxCurrentMa = preferences.getUShort("maxCurrent", config.maxCurrentMa);
  config.ntpEnabled = preferences.getBool("ntp", config.ntpEnabled);
  config.startupAnimation = preferences.getBool("startup", config.startupAnimation);
  config.hourlyEffect = preferences.getBool("hourly", config.hourlyEffect);
  config.setupApTimeoutSeconds = preferences.getUShort("apTimeout", config.setupApTimeoutSeconds);
  readString(preferences, "hostname", config.hostname, sizeof(config.hostname));
  readString(preferences, "ssid", config.wifiSsid, sizeof(config.wifiSsid));
  readString(preferences, "wifiPass", config.wifiPassword, sizeof(config.wifiPassword));
  readString(preferences, "apPass", config.setupApPassword, sizeof(config.setupApPassword));
  readString(preferences, "timezone", config.timezone, sizeof(config.timezone));
  readString(preferences, "hourEffect", config.hourlyEffectId, sizeof(config.hourlyEffectId));
  preferences.end();

  validateConfig(config);
  return true;
}

bool ConfigStore::save(const AppConfig &config) {
  Preferences preferences;
  if (!preferences.begin(Namespace, false)) return false;

  bool success = true;
  success &= preferences.putUShort("version", CurrentConfigVersion) > 0;
  success &= preferences.putUChar("dayB", config.dayBrightness) > 0;
  success &= preferences.putUChar("nightB", config.nightBrightness) > 0;
  success &= preferences.putUChar("nightStart", config.nightStartHour) > 0;
  success &= preferences.putUChar("nightEnd", config.nightEndHour) > 0;
  success &= preferences.putUChar("di", static_cast<uint8_t>(config.dialect)) > 0;
  success &= preferences.putUInt("color", config.wordColor) > 0;
  success &= preferences.putUShort("transition", config.transitionMs) > 0;
  success &= preferences.putUShort("maxCurrent", config.maxCurrentMa) > 0;
  success &= preferences.putBool("ntp", config.ntpEnabled) > 0;
  success &= preferences.putBool("startup", config.startupAnimation) > 0;
  success &= preferences.putBool("hourly", config.hourlyEffect) > 0;
  success &= preferences.putUShort("apTimeout", config.setupApTimeoutSeconds) > 0;
  success &= preferences.putString("hostname", config.hostname) > 0;
  preferences.putString("ssid", config.wifiSsid);
  preferences.putString("wifiPass", config.wifiPassword);
  success &= preferences.putString("apPass", config.setupApPassword) > 0;
  success &= preferences.putString("timezone", config.timezone) > 0;
  success &= preferences.putString("hourEffect", config.hourlyEffectId) > 0;
  preferences.end();
  return success;
}

bool ConfigStore::loadCustomAnimation(CustomAnimation &animation) {
  setDefaultCustomAnimation(animation);

  Preferences preferences;
  if (!preferences.begin(Namespace, true)) return false;
  const size_t storedSize = preferences.getBytesLength("custom");
  if (storedSize != sizeof(animation)) {
    preferences.end();
    return false;
  }

  const size_t bytesRead = preferences.getBytes("custom", &animation, sizeof(animation));
  preferences.end();
  animation.name[sizeof(animation.name) - 1] = '\0';

  if (bytesRead != sizeof(animation) || animation.version != CurrentAnimationVersion ||
      animation.frameCount == 0 || animation.frameCount > MaxCustomFrames) {
    setDefaultCustomAnimation(animation);
    return false;
  }

  if (animation.frameDurationMs < 80) animation.frameDurationMs = 80;
  if (animation.frameDurationMs > 5000) animation.frameDurationMs = 5000;
  return true;
}

bool ConfigStore::saveCustomAnimation(const CustomAnimation &animation) {
  Preferences preferences;
  if (!preferences.begin(Namespace, false)) return false;
  const bool success = preferences.putBytes("custom", &animation, sizeof(animation)) == sizeof(animation);
  preferences.end();
  return success;
}

}  // namespace wortuhr

