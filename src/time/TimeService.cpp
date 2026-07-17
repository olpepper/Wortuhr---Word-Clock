#include "time/TimeService.h"

#include <Arduino.h>
#include <Wire.h>
#include <cstring>
#include <sys/time.h>
#include <time.h>

namespace wortuhr {

void TimeService::begin(const AppConfig &config) {
  bootedAtMs_ = millis();
  Wire.begin();
  rtcAvailable_ = rtc_.begin();
  if (rtcAvailable_ && rtc_.lostPower()) {
    rtc_.adjust(compileTime_);
  }
  configure(config);
}

void TimeService::configure(const AppConfig &config) {
  ntpEnabled_ = config.ntpEnabled;
  strncpy(timezone_, config.timezone, sizeof(timezone_) - 1);
  timezone_[sizeof(timezone_) - 1] = '\0';
  setenv("TZ", timezone_, 1);
  tzset();
  ntpConfigured_ = false;
  if (!ntpEnabled_) ntpSynced_ = false;
}

void TimeService::loop(bool networkConnected, uint32_t nowMs) {
  if (!ntpEnabled_ || !networkConnected) return;

  if (!ntpConfigured_) {
    configTzTime(timezone_, "pool.ntp.org", "time.nist.gov", "de.pool.ntp.org");
    ntpConfigured_ = true;
    lastNtpAttemptAt_ = 0;
  }

  const uint32_t interval = ntpSynced_ ? 21600000UL : 10000UL;
  if (lastNtpAttemptAt_ != 0 && nowMs - lastNtpAttemptAt_ < interval) return;
  lastNtpAttemptAt_ = nowMs;
  syncFromSystemTime();
}

DateTime TimeService::now() {
  if (rtcAvailable_) return rtc_.now();

  struct tm timeInfo;
  if (getLocalTime(&timeInfo, 5)) {
    return DateTime(timeInfo.tm_year + 1900, timeInfo.tm_mon + 1, timeInfo.tm_mday,
                    timeInfo.tm_hour, timeInfo.tm_min, timeInfo.tm_sec);
  }

  return compileTime_ + TimeSpan((millis() - bootedAtMs_) / 1000);
}

bool TimeService::setManual(uint16_t year, uint8_t month, uint8_t day, uint8_t hour,
                            uint8_t minute, uint8_t second) {
  DateTime value(year, month, day, hour, minute, second);
  if (!value.isValid() || year < 2020 || year > 2099) return false;

  if (rtcAvailable_) rtc_.adjust(value);

  struct tm localTime = {};
  localTime.tm_year = year - 1900;
  localTime.tm_mon = month - 1;
  localTime.tm_mday = day;
  localTime.tm_hour = hour;
  localTime.tm_min = minute;
  localTime.tm_sec = second;
  localTime.tm_isdst = -1;
  const time_t epoch = mktime(&localTime);
  if (epoch > 0) {
    const timeval systemTime = {epoch, 0};
    settimeofday(&systemTime, nullptr);
  }
  return true;
}

bool TimeService::rtcAvailable() const {
  return rtcAvailable_;
}

bool TimeService::ntpSynced() const {
  return ntpSynced_;
}

float TimeService::temperatureC() {
  return rtcAvailable_ ? rtc_.getTemperature() : NAN;
}

bool TimeService::syncFromSystemTime() {
  struct tm timeInfo;
  if (!getLocalTime(&timeInfo, 20)) return false;

  if (rtcAvailable_) {
    rtc_.adjust(DateTime(timeInfo.tm_year + 1900, timeInfo.tm_mon + 1, timeInfo.tm_mday,
                         timeInfo.tm_hour, timeInfo.tm_min, timeInfo.tm_sec));
  }
  ntpSynced_ = true;
  return true;
}

}  // namespace wortuhr

