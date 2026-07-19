#pragma once

#include <DNSServer.h>
#include <WiFi.h>

#include "config/AppConfig.h"
#include "display/DisplayEngine.h"

namespace wortuhr {

class NetworkManager {
 public:
  explicit NetworkManager(DisplayEngine &display);

  void begin(const AppConfig &config);
  void loop(uint32_t nowMs);
  void openSetupPortal();

  bool stationConnected() const;
  bool setupPortalActive() const;
  uint8_t setupClientCount() const;
  int32_t signalStrength() const;
  String ipAddress() const;
  String connectedSsid() const;
  String stationState() const;
  uint16_t stationAttemptCount() const;

 private:
  void startStation();
  void startSetupPortal();
  void stopSetupPortal();
  void updateMdns();
  void updateDisplayVisual();

  DisplayEngine &display_;
  DNSServer dns_;
  AppConfig config_{};
  uint32_t stationAttemptStartedAt_ = 0;
  uint32_t setupPortalStartedAt_ = 0;
  uint16_t stationAttemptCount_ = 0;
  int16_t lastStationStatus_ = -1;
  bool setupPortalActive_ = false;
  bool mdnsStarted_ = false;
  bool wasStationConnected_ = false;
};

}  // namespace wortuhr
