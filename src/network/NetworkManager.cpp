#include "network/NetworkManager.h"

#include <ESPmDNS.h>

namespace wortuhr {

namespace {

constexpr uint8_t DnsPort = 53;
constexpr uint32_t StationFallbackDelayMs = 15000;

}  // namespace

NetworkManager::NetworkManager(DisplayEngine &display) : display_(display) {}

void NetworkManager::begin(const AppConfig &config) {
  config_ = config;
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setHostname(config_.hostname);

  if (config_.wifiSsid[0] == '\0') {
    WiFi.mode(WIFI_AP);
    startSetupPortal();
  } else {
    WiFi.mode(WIFI_AP_STA);
    startStation();
  }
}

void NetworkManager::loop(uint32_t nowMs) {
  if (setupPortalActive_) dns_.processNextRequest();

  const bool connected = stationConnected();
  if (connected && !wasStationConnected_) updateMdns();
  wasStationConnected_ = connected;

  if (!connected && config_.wifiSsid[0] != '\0' &&
      nowMs - stationAttemptStartedAt_ >= StationFallbackDelayMs && !setupPortalActive_) {
    startSetupPortal();
  }

  if (connected && setupPortalActive_ && setupClientCount() == 0 &&
      nowMs - setupPortalStartedAt_ >= static_cast<uint32_t>(config_.setupApTimeoutSeconds) * 1000UL) {
    stopSetupPortal();
  }

  updateDisplayVisual();
}

void NetworkManager::openSetupPortal() {
  if (!setupPortalActive_) startSetupPortal();
}

bool NetworkManager::stationConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool NetworkManager::setupPortalActive() const {
  return setupPortalActive_;
}

uint8_t NetworkManager::setupClientCount() const {
  return setupPortalActive_ ? WiFi.softAPgetStationNum() : 0;
}

int32_t NetworkManager::signalStrength() const {
  return stationConnected() ? WiFi.RSSI() : 0;
}

String NetworkManager::ipAddress() const {
  if (stationConnected()) return WiFi.localIP().toString();
  if (setupPortalActive_) return WiFi.softAPIP().toString();
  return String();
}

String NetworkManager::connectedSsid() const {
  return stationConnected() ? WiFi.SSID() : String(config_.wifiSsid);
}

void NetworkManager::startStation() {
  stationAttemptStartedAt_ = millis();
  WiFi.begin(config_.wifiSsid, config_.wifiPassword);
}

void NetworkManager::startSetupPortal() {
  if (WiFi.getMode() == WIFI_STA) WiFi.mode(WIFI_AP_STA);
  const bool hasValidPassword = strlen(config_.setupApPassword) >= 8;
  if (hasValidPassword) {
    WiFi.softAP("WORTUHR-SETUP", config_.setupApPassword);
  } else {
    WiFi.softAP("WORTUHR-SETUP");
  }

  setupPortalStartedAt_ = millis();
  setupPortalActive_ = true;
  dns_.start(DnsPort, "*", WiFi.softAPIP());
  updateDisplayVisual();
}

void NetworkManager::stopSetupPortal() {
  dns_.stop();
  WiFi.softAPdisconnect(false);
  setupPortalActive_ = false;
  updateDisplayVisual();
}

void NetworkManager::updateMdns() {
  if (mdnsStarted_) MDNS.end();
  mdnsStarted_ = MDNS.begin(config_.hostname);
  if (mdnsStarted_) MDNS.addService("http", "tcp", 80);
}

void NetworkManager::updateDisplayVisual() {
  if (!setupPortalActive_) {
    display_.setNetworkVisual(NetworkVisual::Off);
  } else if (setupClientCount() > 0) {
    display_.setNetworkVisual(NetworkVisual::SetupConnected);
  } else {
    display_.setNetworkVisual(NetworkVisual::SetupWaiting);
  }
}

}  // namespace wortuhr
