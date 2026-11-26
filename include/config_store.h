#pragma once

#include <Arduino.h>
#include "rotor_types.h"

namespace config_store {

static constexpr uint32_t kConfigSchemaVersion = 3;
static constexpr size_t kSsidMax = 32;
static constexpr size_t kPassMax = 64;
static constexpr size_t kCallsignMax = 16;
static constexpr size_t kAntennaMax = 32;

struct StoredConfig {
  uint32_t schemaVersion = kConfigSchemaVersion;
  RotorCalibration calibration;
  uint32_t reversalDelayMs = 2000;
  uint32_t motionTimeoutMs = 1000;
  bool hardwareValidated = false;  // physical validation gate; default false

  // Wi-Fi / identity
  char wifiSsid[kSsidMax + 1] = {0};
  char wifiPass[kPassMax + 1] = {0};  // NEVER log
  char callsign[kCallsignMax + 1] = {0};
  char antennaName[kAntennaMax + 1] = {0};
  bool wifiConfigured = false;
  char apSsid[kSsidMax + 1] = "CYD-ROTOR-SETUP";

  // Touch calibration (v3) - LovyanGFX setTouchCalibrate(uint16_t[8])
  bool touchCalibrated = false;
  uint16_t touchCal[8] = {0, 0, 0, 0, 0, 0, 0, 0};
};

StoredConfig defaults();
bool begin();
bool load(StoredConfig& out);
bool save(const StoredConfig& cfg);
bool clear();
// Safe summary for logging/UI - omits password.
String safeSummary(const StoredConfig& cfg);

}  // namespace config_store