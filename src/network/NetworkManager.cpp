#include "network/NetworkManager.h"

#include <ESPmDNS.h>

namespace wortuhr {

namespace {

constexpr uint8_t DnsPort = 53;
constexpr uint32_t StationFallbackDelayMs = 15000;
constexpr uint32_t StationRetryDelayMs = 20000;

}  // namespace

NetworkManager::NetworkManager(DisplayEngine &display) : display_(display) {}

void NetworkManager::begin(const AppConfig &config) {
  config_ = config;
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);

  if (config_.wifiSsid[0] == '\0') {
    WiFi.mode(WIFI_AP);
    startSetupPortal();
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(config_.hostname);
    startStation();
  }
}

void NetworkManager::loop(uint32_t nowMs) {
  if (setupPortalActive_) dns_.processNextRequest();

  const wl_status_t status = WiFi.status();
  const bool connected = stationConnected();
  if (static_cast<int16_t>(status) != lastStationStatus_) {
    lastStationStatus_ = static_cast<int16_t>(status);
    Serial.printf("WLAN-Status: %s (%d)\n", stationState().c_str(), lastStationStatus_);
  }

  if (connected && !wasStationConnected_) {
    updateMdns();
    Serial.printf("WLAN verbunden: %s, IP %s, Signal %ld dBm\n",
                  WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(),
                  static_cast<long>(WiFi.RSSI()));
  } else if (!connected && wasStationConnected_) {
    // Nach einem Verbindungsabbruch beginnt die Fallback-Zeit erneut.
    stationAttemptStartedAt_ = nowMs;
  }
  wasStationConnected_ = connected;

  if (!connected && config_.wifiSsid[0] != '\0') {
    if (!setupPortalActive_ && nowMs - stationAttemptStartedAt_ >= StationFallbackDelayMs) {
      startSetupPortal();
    } else if (nowMs - stationAttemptStartedAt_ >= StationRetryDelayMs) {
      startStation();
    }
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

String NetworkManager::stationState() const {
  if (config_.wifiSsid[0] == '\0') return "Kein Heimnetz konfiguriert";

  switch (WiFi.status()) {
    case WL_CONNECTED:
      return "Verbunden";
    case WL_NO_SSID_AVAIL:
      return "WLAN nicht gefunden. Der ESP32 benötigt ein 2,4-GHz-Netz";
    case WL_CONNECT_FAILED:
      return "Anmeldung fehlgeschlagen. Passwort und Verschlüsselung prüfen";
    case WL_CONNECTION_LOST:
      return "Verbindung verloren. Neuer Versuch läuft";
    case WL_IDLE_STATUS:
    case WL_SCAN_COMPLETED:
      return "Verbindung wird aufgebaut";
    case WL_DISCONNECTED:
    default:
      return "Nicht verbunden. Neuer Versuch läuft";
  }
}

uint16_t NetworkManager::stationAttemptCount() const {
  return stationAttemptCount_;
}

void NetworkManager::startStation() {
  if (config_.wifiSsid[0] == '\0') return;

  const wifi_mode_t mode = WiFi.getMode();
  if (mode == WIFI_OFF || mode == WIFI_AP) {
    WiFi.mode(setupPortalActive_ ? WIFI_AP_STA : WIFI_STA);
  }
  WiFi.setHostname(config_.hostname);
  WiFi.disconnect(false, false);
  stationAttemptStartedAt_ = millis();
  ++stationAttemptCount_;
  Serial.printf("WLAN-Verbindungsversuch %u mit SSID \"%s\", Passwort %s\n",
                stationAttemptCount_, config_.wifiSsid,
                config_.wifiPassword[0] == '\0' ? "nicht gesetzt" : "gesetzt");
  WiFi.begin(config_.wifiSsid, config_.wifiPassword);
}

void NetworkManager::startSetupPortal() {
  const bool stationConfigured = config_.wifiSsid[0] != '\0';
  const bool restartStation = stationConfigured && !stationConnected();
  WiFi.mode(stationConfigured ? WIFI_AP_STA : WIFI_AP);
  const bool hasValidPassword = strlen(config_.setupApPassword) >= 8;
  bool started = false;
  if (hasValidPassword) {
    started = WiFi.softAP("WORTUHR-SETUP", config_.setupApPassword);
  } else {
    started = WiFi.softAP("WORTUHR-SETUP");
  }

  setupPortalStartedAt_ = millis();
  setupPortalActive_ = started;
  if (started) {
    dns_.start(DnsPort, "*", WiFi.softAPIP());
    Serial.printf("Setup-WLAN aktiv: %s\n", WiFi.softAPIP().toString().c_str());
  } else {
    Serial.println("Setup-WLAN konnte nicht gestartet werden");
  }
  if (restartStation) startStation();
  updateDisplayVisual();
}

void NetworkManager::stopSetupPortal() {
  dns_.stop();
  WiFi.softAPdisconnect(false);
  setupPortalActive_ = false;
  if (config_.wifiSsid[0] != '\0') WiFi.mode(WIFI_STA);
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
