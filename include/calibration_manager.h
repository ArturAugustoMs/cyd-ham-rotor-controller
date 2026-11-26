#pragma once

#include <Arduino.h>
#include "config_store.h"
#include "rotor_controller.h"

class CalibrationManager {
 public:
  void begin(RotorController* rotor, config_store::StoredConfig* cfg);
  // Captures current filtered ADC as north/end reference points.
  bool captureNorth();
  bool captureEnd();
  bool setOffsetDeg(float offset, bool persist = true);
  bool setLimits(float minDeg, float maxDeg, bool wrapEnabled, bool persist = true);
  bool setDirectionInverted(bool inv, bool persist = true);
  bool save();
  bool clearCalibration(bool persist = true);

  bool hasNorthCapture() const { return hasNorth_; }
  bool hasEndCapture() const { return hasEnd_; }
  uint16_t capturedNorthRaw() const { return northRaw_; }
  uint16_t capturedEndRaw() const { return endRaw_; }
  String status() const;

 private:
  RotorController* rotor_ = nullptr;
  config_store::StoredConfig* cfg_ = nullptr;
  bool hasNorth_ = false;
  bool hasEnd_ = false;
  uint16_t northRaw_ = 0;
  uint16_t endRaw_ = 0;
};