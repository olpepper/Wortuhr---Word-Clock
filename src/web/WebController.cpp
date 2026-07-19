#include "web/WebController.h"

#include <ArduinoJson.h>
#include <LittleFS.h>
#include <Update.h>
#include <cmath>
#include <cstring>

namespace wortuhr {

namespace {

bool parseColor(const char *value, uint32_t &color) {
  if (value == nullptr || strlen(value) != 7 || value[0] != '#') return false;
  char *end = nullptr;
  const unsigned long parsed = strtoul(value + 1, &end, 16);
  if (end == nullptr || *end != '\0') return false;
  color = parsed & 0xFFFFFF;
  return true;
}

void formatColor(uint32_t color, char output[8]) {
  snprintf(output, 8, "#%06lX", static_cast<unsigned long>(color & 0xFFFFFF));
}

bool validHostname(const char *hostname) {
  const size_t length = hostname == nullptr ? 0 : strlen(hostname);
  if (length == 0 || length > 31 || hostname[0] == '-' || hostname[length - 1] == '-') return false;
  for (size_t index = 0; index < length; ++index) {
    const char character = hostname[index];
    if (!isalnum(static_cast<unsigned char>(character)) && character != '-') return false;
  }
  return true;
}

bool copyIfPresent(JsonVariantConst value, char *target, size_t targetSize) {
  if (!value.is<const char *>()) return false;
  strlcpy(target, value.as<const char *>(), targetSize);
  return true;
}

}  // namespace

WebController::WebController(AppConfig &config, CustomAnimation &customAnimation,
                             ConfigStore &configStore, DisplayEngine &display,
                             EffectEngine &effects, NetworkManager &network,
                             TimeService &timeService)
    : config_(config),
      customAnimation_(customAnimation),
      configStore_(configStore),
      display_(display),
      effects_(effects),
      network_(network),
      timeService_(timeService) {}

void WebController::begin() {
  fileSystemReady_ = LittleFS.begin(true);
  registerRoutes();
  server_.begin();
}

void WebController::loop(uint32_t nowMs) {
  server_.handleClient();
  if (restartAt_ != 0 && static_cast<int32_t>(nowMs - restartAt_) >= 0) ESP.restart();
}

bool WebController::consumeClockRefresh() {
  const bool requested = clockRefreshRequested_;
  clockRefreshRequested_ = false;
  return requested;
}

void WebController::registerRoutes() {
  server_.on("/", HTTP_GET, [this]() { handleRoot(); });
  server_.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
  server_.on("/api/config", HTTP_GET, [this]() { handleGetConfig(); });
  server_.on("/api/config", HTTP_POST, [this]() { handleSaveConfig(); });
  server_.on("/api/config/export", HTTP_GET, [this]() { handleGetConfig(); });
  server_.on("/api/icons", HTTP_GET, [this]() { handleIcons(); });
  server_.on("/api/display/icon", HTTP_POST, [this]() { handlePlayIcon(); });
  server_.on("/api/display/clock", HTTP_POST, [this]() { handleClock(); });
  server_.on("/api/display/custom", HTTP_GET, [this]() { handleGetCustomAnimation(); });
  server_.on("/api/display/custom", HTTP_POST, [this]() { handleSaveCustomAnimation(); });
  server_.on("/api/timer", HTTP_POST, [this]() { handleTimer(); });
  server_.on("/api/time", HTTP_POST, [this]() { handleSetTime(); });
  server_.on("/api/network/setup", HTTP_POST, [this]() { handleSetupPortal(); });
  server_.on("/api/system/restart", HTTP_POST, [this]() { handleRestart(); });

  server_.on(
      "/api/system/firmware", HTTP_POST,
      [this]() {
        JsonDocument response;
        response["ok"] = firmwareUploadSucceeded_ && !Update.hasError();
        sendJson(response, response["ok"].as<bool>() ? 200 : 500);
        if (response["ok"].as<bool>()) restartAt_ = millis() + 800;
      },
      [this]() { handleFirmwareUpload(); });

  server_.on("/generate_204", HTTP_GET, [this]() { handleRoot(); });
  server_.on("/hotspot-detect.html", HTTP_GET, [this]() { handleRoot(); });
  server_.on("/fwlink", HTTP_GET, [this]() { handleRoot(); });
  server_.on("/ncsi.txt", HTTP_GET, [this]() { handleRoot(); });

  if (fileSystemReady_) {
    server_.serveStatic("/", LittleFS, "/");
  }
  server_.onNotFound([this]() { handleNotFound(); });
}

void WebController::handleRoot() {
  if (fileSystemReady_ && LittleFS.exists("/index.html")) {
    File file = LittleFS.open("/index.html", "r");
    server_.streamFile(file, "text/html; charset=utf-8");
    file.close();
    return;
  }

  server_.send(503, "text/html; charset=utf-8",
               "<!doctype html><html lang='de'><meta charset='utf-8'><title>Wortuhr</title>"
               "<body><h1>Wortuhr</h1><p>Das LittleFS-Dateisystem wurde noch nicht übertragen.</p></body></html>");
}

void WebController::handleStatus() {
  JsonDocument document;
  const DateTime current = timeService_.now();
  char timeText[24];
  snprintf(timeText, sizeof(timeText), "%02u.%02u.%04u %02u:%02u:%02u",
           current.day(), current.month(), current.year(), current.hour(), current.minute(), current.second());
  document["time"] = timeText;
  document["rtcAvailable"] = timeService_.rtcAvailable();
  document["ntpSynced"] = timeService_.ntpSynced();
  const float temperature = timeService_.temperatureC();
  if (isfinite(temperature)) document["temperatureC"] = serialized(String(temperature, 1));
  document["uptimeSeconds"] = millis() / 1000UL;
  document["freeHeap"] = ESP.getFreeHeap();

  JsonObject network = document["network"].to<JsonObject>();
  network["stationConnected"] = network_.stationConnected();
  network["setupPortalActive"] = network_.setupPortalActive();
  network["setupClients"] = network_.setupClientCount();
  network["ip"] = network_.ipAddress();
  network["ssid"] = network_.connectedSsid();
  network["rssi"] = network_.signalStrength();
  network["hostname"] = config_.hostname;
  network["state"] = network_.stationState();
  network["attempts"] = network_.stationAttemptCount();

  JsonObject display = document["display"].to<JsonObject>();
  display["brightness"] = display_.brightnessPercent();
  display["scene"] = effects_.sceneName();
  display["timerRemainingSeconds"] = effects_.timerRemainingSeconds(millis());
  char rows[layout::Height][layout::Width + 1];
  display_.activeRows(rows);
  JsonArray matrix = display["matrix"].to<JsonArray>();
  for (uint8_t y = 0; y < layout::Height; ++y) matrix.add(rows[y]);

  sendJson(document);
}

void WebController::handleGetConfig() {
  JsonDocument document;
  appendConfig(document);
  sendJson(document);
}

void WebController::handleSaveConfig() {
  JsonDocument document;
  if (!readJsonBody(document)) return;

  const String previousSsid(config_.wifiSsid);
  const String previousHostname(config_.hostname);
  const String previousApPassword(config_.setupApPassword);

  if (!document["dayBrightness"].isNull()) config_.dayBrightness = document["dayBrightness"].as<uint8_t>();
  if (!document["nightBrightness"].isNull()) config_.nightBrightness = document["nightBrightness"].as<uint8_t>();
  if (!document["nightStartHour"].isNull()) config_.nightStartHour = document["nightStartHour"].as<uint8_t>();
  if (!document["nightEndHour"].isNull()) config_.nightEndHour = document["nightEndHour"].as<uint8_t>();
  if (!document["dialect"].isNull()) config_.dialect = static_cast<Dialect>(document["dialect"].as<uint8_t>());
  if (!document["transitionMs"].isNull()) config_.transitionMs = document["transitionMs"].as<uint16_t>();
  if (!document["maxCurrentMa"].isNull()) config_.maxCurrentMa = document["maxCurrentMa"].as<uint16_t>();
  if (!document["ntpEnabled"].isNull()) config_.ntpEnabled = document["ntpEnabled"].as<bool>();
  if (!document["startupAnimation"].isNull()) config_.startupAnimation = document["startupAnimation"].as<bool>();
  if (!document["hourlyEffect"].isNull()) config_.hourlyEffect = document["hourlyEffect"].as<bool>();
  if (!document["setupApTimeoutSeconds"].isNull()) {
    config_.setupApTimeoutSeconds = document["setupApTimeoutSeconds"].as<uint16_t>();
  }

  uint32_t color = config_.wordColor;
  if (!document["wordColor"].isNull() && !parseColor(document["wordColor"], color)) {
    sendError(400, "Ungültige Farbe");
    return;
  }
  config_.wordColor = color;

  if (!document["hostname"].isNull()) {
    const char *hostname = document["hostname"];
    if (!validHostname(hostname)) {
      sendError(400, "Ungültiger Hostname");
      return;
    }
    strlcpy(config_.hostname, hostname, sizeof(config_.hostname));
  }

  copyIfPresent(document["wifiSsid"], config_.wifiSsid, sizeof(config_.wifiSsid));
  const char *wifiPassword = document["wifiPassword"] | "";
  if (wifiPassword[0] != '\0') strlcpy(config_.wifiPassword, wifiPassword, sizeof(config_.wifiPassword));
  if (document["forgetWifi"] | false) {
    config_.wifiSsid[0] = '\0';
    config_.wifiPassword[0] = '\0';
  }

  const char *apPassword = document["setupApPassword"] | "";
  if (apPassword[0] != '\0') {
    if (strlen(apPassword) < 8) {
      sendError(400, "Das Setup-Passwort benötigt mindestens acht Zeichen");
      return;
    }
    strlcpy(config_.setupApPassword, apPassword, sizeof(config_.setupApPassword));
  }

  copyIfPresent(document["timezone"], config_.timezone, sizeof(config_.timezone));
  copyIfPresent(document["hourlyEffectId"], config_.hourlyEffectId, sizeof(config_.hourlyEffectId));
  validateConfig(config_);

  const bool restartRequired = previousSsid != config_.wifiSsid || previousHostname != config_.hostname ||
                               previousApPassword != config_.setupApPassword || wifiPassword[0] != '\0';

  if (!configStore_.save(config_)) {
    sendError(500, "Die Konfiguration konnte nicht gespeichert werden");
    return;
  }

  display_.setPowerLimit(config_.maxCurrentMa);
  timeService_.configure(config_);
  clockRefreshRequested_ = true;

  JsonDocument response;
  response["ok"] = true;
  response["restartRequired"] = restartRequired;
  response["restartScheduled"] = restartRequired;
  sendJson(response);
  if (restartRequired) restartAt_ = millis() + 1500;
}

void WebController::handleIcons() {
  JsonDocument document;
  JsonArray icons = document["icons"].to<JsonArray>();
  for (size_t index = 0; index < EffectEngine::builtinCount(); ++index) {
    JsonObject icon = icons.add<JsonObject>();
    icon["id"] = EffectEngine::builtinId(index);
    icon["label"] = EffectEngine::builtinLabel(index);
  }
  sendJson(document);
}

void WebController::handlePlayIcon() {
  JsonDocument document;
  if (!readJsonBody(document)) return;

  uint32_t color = config_.wordColor;
  if (!document["color"].isNull() && !parseColor(document["color"], color)) {
    sendError(400, "Ungültige Farbe");
    return;
  }
  const char *id = document["id"] | "";
  const uint16_t speed = constrain(document["speedMs"] | 400, 80, 5000);
  const uint8_t loops = constrain(document["loops"] | 3, 1, 30);
  if (!effects_.playBuiltin(id, color, speed, loops)) {
    sendError(404, "Unbekanntes Piktogramm");
    return;
  }

  JsonDocument response;
  response["ok"] = true;
  sendJson(response);
}

void WebController::handleClock() {
  effects_.stop();
  clockRefreshRequested_ = true;
  JsonDocument response;
  response["ok"] = true;
  sendJson(response);
}

void WebController::handleGetCustomAnimation() {
  JsonDocument document;
  document["name"] = customAnimation_.name;
  document["frameDurationMs"] = customAnimation_.frameDurationMs;
  document["loops"] = customAnimation_.loops;
  char color[8];
  formatColor(customAnimation_.color, color);
  document["color"] = color;

  JsonArray frames = document["frames"].to<JsonArray>();
  for (uint8_t frame = 0; frame < customAnimation_.frameCount; ++frame) {
    JsonArray rows = frames.add<JsonArray>();
    for (uint8_t y = 0; y < layout::Height; ++y) {
      char row[layout::Width + 1];
      for (uint8_t x = 0; x < layout::Width; ++x) {
        row[x] = (customAnimation_.rows[frame][y] & (1U << x)) != 0 ? '1' : '0';
      }
      row[layout::Width] = '\0';
      rows.add(row);
    }
  }
  sendJson(document);
}

void WebController::handleSaveCustomAnimation() {
  JsonDocument document;
  if (!readJsonBody(document)) return;
  if (!document["frames"].is<JsonArray>()) {
    sendError(400, "Animationsbilder fehlen");
    return;
  }

  CustomAnimation animation;
  setDefaultCustomAnimation(animation);
  copyIfPresent(document["name"], animation.name, sizeof(animation.name));
  animation.frameDurationMs = constrain(document["frameDurationMs"] | 400, 80, 5000);
  animation.loops = constrain(document["loops"] | 3, 1, 30);
  if (!document["color"].isNull() && !parseColor(document["color"], animation.color)) {
    sendError(400, "Ungültige Farbe");
    return;
  }

  JsonArrayConst frames = document["frames"].as<JsonArrayConst>();
  if (frames.size() == 0 || frames.size() > MaxCustomFrames) {
    sendError(400, "Es sind ein bis acht Animationsbilder erlaubt");
    return;
  }

  animation.frameCount = frames.size();
  uint8_t frameIndex = 0;
  for (JsonArrayConst rows : frames) {
    if (rows.size() != layout::Height) {
      sendError(400, "Jedes Animationsbild benötigt zehn Zeilen");
      return;
    }
    uint8_t y = 0;
    for (JsonVariantConst rowValue : rows) {
      const char *row = rowValue.as<const char *>();
      if (row == nullptr || strlen(row) != layout::Width) {
        sendError(400, "Jede Zeile benötigt elf Positionen");
        return;
      }
      for (uint8_t x = 0; x < layout::Width; ++x) {
        if (row[x] == '1') animation.rows[frameIndex][y] |= 1U << x;
      }
      ++y;
    }
    ++frameIndex;
  }

  customAnimation_ = animation;
  const bool save = document["save"] | true;
  if (save && !configStore_.saveCustomAnimation(customAnimation_)) {
    sendError(500, "Die Animation konnte nicht gespeichert werden");
    return;
  }
  effects_.playCustom(customAnimation_);

  JsonDocument response;
  response["ok"] = true;
  sendJson(response);
}

void WebController::handleTimer() {
  JsonDocument document;
  if (!readJsonBody(document)) return;
  const uint32_t seconds = document["seconds"] | 0;
  if (seconds == 0) {
    effects_.stop();
    clockRefreshRequested_ = true;
  } else if (seconds <= 86400) {
    uint32_t color = config_.wordColor;
    if (!document["color"].isNull() && !parseColor(document["color"], color)) {
      sendError(400, "Ungültige Farbe");
      return;
    }
    effects_.startTimer(seconds, color);
  } else {
    sendError(400, "Der Timer darf höchstens 24 Stunden laufen");
    return;
  }

  JsonDocument response;
  response["ok"] = true;
  sendJson(response);
}

void WebController::handleSetTime() {
  JsonDocument document;
  if (!readJsonBody(document)) return;
  const bool success = timeService_.setManual(
      document["year"] | 0, document["month"] | 0, document["day"] | 0,
      document["hour"] | 0, document["minute"] | 0, document["second"] | 0);
  if (!success) {
    sendError(400, "Ungültige Zeitangabe");
    return;
  }
  clockRefreshRequested_ = true;
  JsonDocument response;
  response["ok"] = true;
  sendJson(response);
}

void WebController::handleSetupPortal() {
  network_.openSetupPortal();
  JsonDocument response;
  response["ok"] = true;
  sendJson(response);
}

void WebController::handleRestart() {
  JsonDocument response;
  response["ok"] = true;
  sendJson(response);
  restartAt_ = millis() + 500;
}

void WebController::handleFirmwareUpload() {
  HTTPUpload &upload = server_.upload();
  if (upload.status == UPLOAD_FILE_START) {
    firmwareUploadSucceeded_ = Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (upload.status == UPLOAD_FILE_WRITE && firmwareUploadSucceeded_) {
    firmwareUploadSucceeded_ = Update.write(upload.buf, upload.currentSize) == upload.currentSize;
  } else if (upload.status == UPLOAD_FILE_END && firmwareUploadSucceeded_) {
    firmwareUploadSucceeded_ = Update.end(true);
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
    firmwareUploadSucceeded_ = false;
  }
}

void WebController::handleNotFound() {
  if (server_.uri().startsWith("/api/")) {
    sendError(404, "API-Endpunkt nicht gefunden");
    return;
  }
  if (network_.setupPortalActive()) {
    server_.sendHeader("Location", String("http://") + network_.ipAddress() + "/", true);
    server_.send(302, "text/plain", "");
    return;
  }
  server_.send(404, "text/plain; charset=utf-8", "Nicht gefunden");
}

bool WebController::readJsonBody(JsonDocument &document) {
  if (!server_.hasArg("plain")) {
    sendError(400, "JSON-Inhalt fehlt");
    return false;
  }
  const DeserializationError error = deserializeJson(document, server_.arg("plain"));
  if (error) {
    sendError(400, "Ungültiges JSON");
    return false;
  }
  return true;
}

void WebController::sendJson(const JsonDocument &document, int statusCode) {
  String response;
  serializeJson(document, response);
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(statusCode, "application/json; charset=utf-8", response);
}

void WebController::sendError(int statusCode, const char *message) {
  JsonDocument document;
  document["ok"] = false;
  document["error"] = message;
  sendJson(document, statusCode);
}

void WebController::appendConfig(JsonDocument &document) const {
  document["version"] = config_.version;
  document["dayBrightness"] = config_.dayBrightness;
  document["nightBrightness"] = config_.nightBrightness;
  document["nightStartHour"] = config_.nightStartHour;
  document["nightEndHour"] = config_.nightEndHour;
  char color[8];
  formatColor(config_.wordColor, color);
  document["wordColor"] = color;
  document["dialect"] = static_cast<uint8_t>(config_.dialect);
  document["transitionMs"] = config_.transitionMs;
  document["maxCurrentMa"] = config_.maxCurrentMa;
  document["ntpEnabled"] = config_.ntpEnabled;
  document["startupAnimation"] = config_.startupAnimation;
  document["hourlyEffect"] = config_.hourlyEffect;
  document["setupApTimeoutSeconds"] = config_.setupApTimeoutSeconds;
  document["hostname"] = config_.hostname;
  document["wifiSsid"] = config_.wifiSsid;
  document["wifiPasswordConfigured"] = config_.wifiPassword[0] != '\0';
  document["setupApPasswordConfigured"] = config_.setupApPassword[0] != '\0';
  document["timezone"] = config_.timezone;
  document["hourlyEffectId"] = config_.hourlyEffectId;
}

}  // namespace wortuhr
