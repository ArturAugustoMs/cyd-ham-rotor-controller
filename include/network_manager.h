#pragma once

#include <Arduino.h>
#include "config_store.h"

class NetworkManager {
 public:
  bool begin(const config_store::StoredConfig& cfg);
  void update(uint32_t nowMs);
  bool isApMode() const { return apMode_; }
  bool isStaConnected() const;
  String ipString() const;
  String statusString() const;

 private:
  bool startAp(const config_store::StoredConfig& cfg);
  bool startSta(const config_store::StoredConfig& cfg);

  bool apMode_ = false;
  bool staAttempted_ = false;
  uint32_t lastAttemptMs_ = 0;
  uint32_t nextRetryMs_ = 15000;
  uint32_t retryCount_ = 0;
};