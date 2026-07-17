#include <Arduino.h>

#include "config/AppConfig.h"
#include "config/ConfigStore.h"
#include "core/ClockPhrase.h"
#include "display/ClockRenderer.h"
#include "display/DisplayEngine.h"
#include "effects/EffectEngine.h"
#include "network/NetworkManager.h"
#include "time/TimeService.h"
#include "web/WebController.h"

using namespace wortuhr;

namespace {

AppConfig config;
CustomAnimation customAnimation;
ConfigStore configStore;
DisplayEngine display;
EffectEngine effects(display);
NetworkManager network(display);
TimeService timeService;
WebController web(config, customAnimation, configStore, display, effects, network, timeService);

int lastMinute = -1;
int lastHour = -1;
uint32_t lastClockPollAt = 0;
bool clockRefreshRequested = true;

void showClock(const DateTime &current, bool useTransition) {
  const ClockPhrase phrase = buildClockPhrase(current.hour(), current.minute(), config.dialect);
  const FrameBuffer frame = ClockRenderer::render(phrase, colorFromRgb(config.wordColor));
  display.setBrightnessPercent(brightnessForHour(current.hour(), config));
  display.showFrame(frame, useTransition ? config.transitionMs : 0);
  clockRefreshRequested = false;
}

void updateClock(uint32_t nowMs) {
  if (nowMs - lastClockPollAt < 200) return;
  lastClockPollAt = nowMs;

  const DateTime current = timeService.now();
  const bool minuteChanged = current.minute() != lastMinute || current.hour() != lastHour;
  if (minuteChanged) {
    lastMinute = current.minute();
    lastHour = current.hour();
    display.setBrightnessPercent(brightnessForHour(current.hour(), config));

    if (current.minute() == 0 && config.hourlyEffect && !effects.active()) {
      effects.playBuiltin(config.hourlyEffectId, config.wordColor, 350, 3);
      clockRefreshRequested = true;
      return;
    }
    clockRefreshRequested = true;
  }

  if (clockRefreshRequested && !effects.active()) showClock(current, true);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("Wortuhr startet");

  configStore.load(config);
  configStore.loadCustomAnimation(customAnimation);
  display.begin(config.maxCurrentMa);
  timeService.begin(config);
  network.begin(config);
  web.begin();

  const DateTime current = timeService.now();
  lastMinute = current.minute();
  lastHour = current.hour();
  display.setBrightnessPercent(brightnessForHour(current.hour(), config));

  if (config.startupAnimation) {
    effects.playBuiltin("startup", config.wordColor, 180, 1);
  } else {
    showClock(current, false);
  }
}

void loop() {
  const uint32_t nowMs = millis();
  network.loop(nowMs);
  timeService.loop(network.stationConnected(), nowMs);
  web.loop(nowMs);
  effects.loop(nowMs);

  if (web.consumeClockRefresh()) {
    effects.stop();
    clockRefreshRequested = true;
  }
  if (effects.consumeClockRefresh()) clockRefreshRequested = true;

  updateClock(nowMs);
  display.loop(nowMs);
  yield();
}
