#pragma once

#include <ArduinoJson.h>
#include <WebServer.h>

#include "config/AppConfig.h"
#include "config/ConfigStore.h"
#include "display/DisplayEngine.h"
#include "effects/EffectEngine.h"
#include "network/NetworkManager.h"
#include "time/TimeService.h"

namespace wortuhr {

class WebController {
 public:
  WebController(AppConfig &config, CustomAnimation &customAnimation, ConfigStore &configStore,
                DisplayEngine &display, EffectEngine &effects, NetworkManager &network,
                TimeService &timeService);

  void begin();
  void loop(uint32_t nowMs);
  bool consumeClockRefresh();

 private:
  void registerRoutes();
  void handleRoot();
  void handleStatus();
  void handleGetConfig();
  void handleSaveConfig();
  void handleIcons();
  void handlePlayIcon();
  void handleClock();
  void handleGetCustomAnimation();
  void handleSaveCustomAnimation();
  void handleTimer();
  void handleSetTime();
  void handleSetupPortal();
  void handleRestart();
  void handleFirmwareUpload();
  void handleNotFound();

  bool readJsonBody(JsonDocument &document);
  void sendJson(const JsonDocument &document, int statusCode = 200);
  void sendError(int statusCode, const char *message);
  void appendConfig(JsonDocument &document) const;

  AppConfig &config_;
  CustomAnimation &customAnimation_;
  ConfigStore &configStore_;
  DisplayEngine &display_;
  EffectEngine &effects_;
  NetworkManager &network_;
  TimeService &timeService_;
  WebServer server_{80};
  uint32_t restartAt_ = 0;
  bool clockRefreshRequested_ = false;
  bool fileSystemReady_ = false;
  bool firmwareUploadSucceeded_ = false;
};

}  // namespace wortuhr

