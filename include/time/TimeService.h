#pragma once

#include <RTClib.h>

#include "config/AppConfig.h"

namespace wortuhr {

class TimeService {
 public:
  void begin(const AppConfig &config);
  void configure(const AppConfig &config);
  void loop(bool networkConnected, uint32_t nowMs);
  DateTime now();
  bool setManual(uint16_t year, uint8_t month, uint8_t day, uint8_t hour, uint8_t minute, uint8_t second);

  bool rtcAvailable() const;
  bool ntpSynced() const;
  float temperatureC();

 private:
  bool syncFromSystemTime();

  RTC_DS3231 rtc_;
  DateTime compileTime_{F(__DATE__), F(__TIME__)};
  uint32_t bootedAtMs_ = 0;
  uint32_t lastNtpAttemptAt_ = 0;
  bool rtcAvailable_ = false;
  bool ntpEnabled_ = true;
  bool ntpConfigured_ = false;
  bool ntpSynced_ = false;
  char timezone_[64] = "CET-1CEST,M3.5.0/2,M10.5.0/3";
};

}  // namespace wortuhr

