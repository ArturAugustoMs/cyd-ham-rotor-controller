#pragma once

#include <Arduino.h>
#include "config_store.h"
#include "rotor_types.h"

class RotorController {
 public:
  bool begin();
  void update(uint32_t nowMs);

  // Intent only - never directly energizes relays.
  void requestMotion(MotionRequest req);
  void requestStop();

  // Calibration/config management
  bool setCalibration(const RotorCalibration& cal, bool persist = true);
  bool setLimits(float minDeg, float maxDeg, bool wrapEnabled, bool persist = true);
  bool setHardwareValidated(bool validated, bool persist = true);
  bool setReversalDelayMs(uint32_t ms, bool persist = true);
  bool setMotionTimeoutMs(uint32_t ms, bool persist = true);

  const RotorState& state() const { return state_; }
  const config_store::StoredConfig& config() const { return config_; }

 private:
  void updateAdc(uint32_t nowMs);
  void applySafety(uint32_t nowMs);
  void enforceRelayOutputs();  // always safe; no energize when gated

  RotorState state_{};
  config_store::StoredConfig config_{};
  bool initialized_ = false;
  bool filterPrimed_ = false;
  uint32_t lastAdcMs_ = 0;
};