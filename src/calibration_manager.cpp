#include "calibration_manager.h"

#include "rotor_calibration.h"

void CalibrationManager::begin(RotorController* rotor, config_store::StoredConfig* cfg) {
  rotor_ = rotor;
  cfg_ = cfg;
  hasNorth_ = false;
  hasEnd_ = false;
}

bool CalibrationManager::captureNorth() {
  if (!rotor_) return false;
  const auto& s = rotor_->state();
  northRaw_ = static_cast<uint16_t>(s.adcFiltered);
  hasNorth_ = true;
  return true;
}

bool CalibrationManager::captureEnd() {
  if (!rotor_) return false;
  const auto& s = rotor_->state();
  endRaw_ = static_cast<uint16_t>(s.adcFiltered);
  hasEnd_ = true;
  return true;
}

bool CalibrationManager::setOffsetDeg(float offset, bool persist) {
  if (!cfg_) return false;
  cfg_->calibration.offsetDeg = offset;
  bool ok = rotor_->setCalibration(cfg_->calibration, persist);
  return ok;
}

bool CalibrationManager::setLimits(float minDeg, float maxDeg, bool wrapEnabled, bool persist) {
  if (!cfg_ || !rotor_) return false;
  return rotor_->setLimits(minDeg, maxDeg, wrapEnabled, persist);
}

bool CalibrationManager::setDirectionInverted(bool inv, bool persist) {
  if (!cfg_ || !rotor_) return false;
  cfg_->calibration.invertDirection = inv;
  return rotor_->setCalibration(cfg_->calibration, persist);
}

bool CalibrationManager::save() {
  if (!rotor_ || !cfg_) return false;
  if (!hasNorth_ || !hasEnd_) return false;
  RotorCalibration c = cfg_->calibration;
  c.version = rotor_logic::kCalibrationVersion;
  c.calibrated = true;
  c.rawNorth = northRaw_;
  c.rawEnd = endRaw_;
  c.degNorth = 0.0f;
  c.degEnd = 359.0f; // default full-scale; operator can refine via limits
  if (!rotor_logic::isCalibrationValid(c)) return false;
  cfg_->calibration = c;
  return rotor_->setCalibration(c, true);
}

bool CalibrationManager::clearCalibration(bool persist) {
  if (!rotor_ || !cfg_) return false;
  hasNorth_ = hasEnd_ = false;
  cfg_->calibration = rotor_logic::defaultCalibration();
  cfg_->calibration.calibrated = false;
  return rotor_->setCalibration(cfg_->calibration, persist);
}

String CalibrationManager::status() const {
  String s;
  s += "north=" + String(hasNorth_ ? String(northRaw_) : String("-"));
  s += " end=" + String(hasEnd_ ? String(endRaw_) : String("-"));
  if (cfg_) s += " cal=" + String(cfg_->calibration.calibrated ? "1" : "0");
  return s;
}