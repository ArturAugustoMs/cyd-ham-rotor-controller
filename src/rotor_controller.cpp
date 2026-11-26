#include "rotor_controller.h"

#include "app_config.h"
#include "board_pins.h"
#include "rotor_calibration.h"
#include "safety_state_machine.h"

bool RotorController::begin() {
  config_store::begin();
  config_store::load(config_);

  state_ = RotorState{};
  state_.calibration = config_.calibration;
  state_.reversalDelayMs = config_.reversalDelayMs;
  state_.motionRequestTimeoutMs = config_.motionTimeoutMs;
  state_.hardwareValidated = config_.hardwareValidated;
  state_.powerControlEnabled = (ROTOR_POWER_CONTROL_ENABLED != 0);
  state_.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
  state_.relayDirection = RelayDirection::NONE;
  state_.motionRequest = MotionRequest::NONE;
  state_.positionValid = PositionValidity::INVALID;
  state_.fault = config_.calibration.calibrated ? RotorFault::NONE : RotorFault::CALIBRATION_MISSING;

  pinMode(ROTOR_ADC_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(ROTOR_ADC_PIN, ADC_11db);

  // Relay safe boot: always OFF/HIGH regardless of validation state.
  digitalWrite(ROTOR_RELAY_CW_PIN, RELAY_OFF_LEVEL);
  digitalWrite(ROTOR_RELAY_CCW_PIN, RELAY_OFF_LEVEL);
  pinMode(ROTOR_RELAY_CW_PIN, OUTPUT);
  pinMode(ROTOR_RELAY_CCW_PIN, OUTPUT);
  digitalWrite(ROTOR_RELAY_CW_PIN, RELAY_OFF_LEVEL);
  digitalWrite(ROTOR_RELAY_CCW_PIN, RELAY_OFF_LEVEL);

  initialized_ = true;
  return true;
}

void RotorController::requestMotion(MotionRequest req) {
  // Record intent only. Safety state machine decides if physical output is allowed.
  if (req == MotionRequest::NONE) return;
  state_.motionRequest = req;
  state_.motionRequestMs = millis();
}

void RotorController::requestStop() {
  state_.motionRequest = MotionRequest::STOP;
  state_.motionRequestMs = millis();
}

bool RotorController::setCalibration(const RotorCalibration& cal, bool persist) {
  RotorCalibration c = cal;
  c.version = rotor_logic::kCalibrationVersion;
  if (!rotor_logic::isCalibrationValid(c)) {
    state_.fault = RotorFault::CALIBRATION_INVALID;
    return false;
  }
  config_.calibration = c;
  state_.calibration = c;
  state_.fault = c.calibrated ? RotorFault::NONE : RotorFault::CALIBRATION_MISSING;
  return persist ? config_store::save(config_) : true;
}

bool RotorController::setLimits(float minDeg, float maxDeg, bool wrapEnabled, bool persist) {
  RotorCalibration c = config_.calibration;
  c.minLimitDeg = minDeg;
  c.maxLimitDeg = maxDeg;
  c.wrapEnabled = wrapEnabled;
  if (!rotor_logic::isCalibrationValid(c)) return false;
  config_.calibration = c;
  state_.calibration = c;
  return persist ? config_store::save(config_) : true;
}

bool RotorController::setHardwareValidated(bool validated, bool persist) {
  // Can only be set true by explicit validation workflow; we record it.
  config_.hardwareValidated = validated;
  state_.hardwareValidated = validated;
  return persist ? config_store::save(config_) : true;
}

bool RotorController::setReversalDelayMs(uint32_t ms, bool persist) {
  config_.reversalDelayMs = ms;
  state_.reversalDelayMs = ms;
  return persist ? config_store::save(config_) : true;
}

bool RotorController::setMotionTimeoutMs(uint32_t ms, bool persist) {
  config_.motionTimeoutMs = ms;
  state_.motionRequestTimeoutMs = ms;
  return persist ? config_store::save(config_) : true;
}

void RotorController::update(uint32_t nowMs) {
  if (!initialized_) begin();
  updateAdc(nowMs);
  applySafety(nowMs);
  enforceRelayOutputs();
}

void RotorController::updateAdc(uint32_t nowMs) {
  if ((nowMs - lastAdcMs_) < ADC_READ_INTERVAL_MS) return;
  lastAdcMs_ = nowMs;

  uint32_t acc = 0;
  for (int i = 0; i < ADC_SAMPLES_PER_READ; ++i) {
    acc += analogRead(ROTOR_ADC_PIN);
    delayMicroseconds(150);
  }
  const uint16_t raw = static_cast<uint16_t>(acc / ADC_SAMPLES_PER_READ);
  const uint32_t mv = analogReadMilliVolts(ROTOR_ADC_PIN);

  if (!filterPrimed_) {
    state_.adcFiltered = static_cast<float>(raw);
    filterPrimed_ = true;
  } else {
    state_.adcFiltered = (ADC_FILTER_ALPHA * raw) + ((1.0f - ADC_FILTER_ALPHA) * state_.adcFiltered);
  }

  state_.adcRaw = raw;
  state_.adcMillivolts = mv;
  state_.lastAdcSampleMs = nowMs;

  // Fault detection
  if (mv >= ADC_MAX_INPUT_MV) {
    state_.positionValid = PositionValidity::INVALID;
    state_.azimuthKnown = false;
    state_.fault = RotorFault::ADC_OVER_VOLTAGE;
    return;
  }
  if (raw > 4095) {
    state_.positionValid = PositionValidity::INVALID;
    state_.azimuthKnown = false;
    state_.fault = RotorFault::ADC_OUT_OF_RANGE;
    return;
  }

  if (!config_.calibration.calibrated) {
    state_.positionValid = PositionValidity::INVALID;
    state_.azimuthKnown = false;
    state_.fault = RotorFault::CALIBRATION_MISSING;
    return;
  }

  float az = 0.0f;
  if (!rotor_logic::mapRawToAzimuth(config_.calibration, state_.adcFiltered, az)) {
    state_.positionValid = PositionValidity::INVALID;
    state_.azimuthKnown = false;
    state_.fault = RotorFault::CALIBRATION_INVALID;
    return;
  }

  state_.azimuthDeg = az;
  state_.azimuthKnown = true;
  state_.positionValid = PositionValidity::VALID;
  if (state_.fault == RotorFault::CALIBRATION_MISSING || state_.fault == RotorFault::CALIBRATION_INVALID ||
      state_.fault == RotorFault::ADC_OUT_OF_RANGE || state_.fault == RotorFault::ADC_OVER_VOLTAGE ||
      state_.fault == RotorFault::ADC_NOT_INITIALIZED) {
    state_.fault = RotorFault::NONE;
  }

  if (!rotor_logic::isWithinLimits(config_.calibration, az)) {
    // Position is valid but outside configured limits - fault reported.
    state_.fault = RotorFault::LIMIT_VIOLATION;
  }
}

void RotorController::applySafety(uint32_t nowMs) {
  rotor_logic::SafetyInputs in;
  in.nowMs = nowMs;
  in.estop = false;
  in.positionValid = (state_.positionValid == PositionValidity::VALID);
  in.calibrationValid = config_.calibration.calibrated && rotor_logic::isCalibrationValid(config_.calibration);
  in.hardwareValidated = state_.hardwareValidated;
  in.powerControlEnabled = state_.powerControlEnabled;
  in.requestedMotion = state_.motionRequest;
  in.currentAzimuthDeg = state_.azimuthDeg;
  in.motionTimeoutMs = state_.motionRequestTimeoutMs;
  in.reversalDelayMs = state_.reversalDelayMs;

  // Limit detection: block movement further into limit.
  if (state_.azimuthKnown) {
    const float az = state_.azimuthDeg;
    in.atCwLimit = !rotor_logic::isWithinLimits(config_.calibration, rotor_logic::normalizeDeg360(az + 1.0f));
    in.atCcwLimit = !rotor_logic::isWithinLimits(config_.calibration, rotor_logic::normalizeDeg360(az - 1.0f));
    // Simple boundary stop when already outside.
    if (!rotor_logic::isWithinLimits(config_.calibration, az)) {
      in.atCwLimit = true;
      in.atCcwLimit = true;
    }
  }

  rotor_logic::evaluateSafety(state_, in);
}

void RotorController::enforceRelayOutputs() {
  // HARD GATE: never energize unless both flags true.
  const bool mayEnergize = (state_.hardwareValidated && state_.powerControlEnabled &&
                            state_.relayOutputEnabled == RelayOutputState::OUTPUT_ENABLED);

  bool cwOn = false;
  bool ccwOn = false;
  if (mayEnergize) {
    cwOn = state_.relayDirection == RelayDirection::CW;
    ccwOn = state_.relayDirection == RelayDirection::CCW;
  }

  // Interlock: never both on.
  if (cwOn && ccwOn) {
    cwOn = false;
    ccwOn = false;
  }

  // When not allowed, force OFF.
  if (!state_.hardwareValidated || !state_.powerControlEnabled) {
    cwOn = false;
    ccwOn = false;
    state_.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
    state_.relayDirection = RelayDirection::NONE;
  }

  digitalWrite(ROTOR_RELAY_CW_PIN, cwOn ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
  digitalWrite(ROTOR_RELAY_CCW_PIN, ccwOn ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);
}