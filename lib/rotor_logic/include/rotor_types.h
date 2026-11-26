#pragma once

#include <stdint.h>

// Rigorous state separation required by Phase 2:
// - POSITION_VALID: sensor reading is trustworthy.
// - MOTION_REQUESTED: a movement command exists.
// - RELAY_OUTPUT_ENABLED: physical relay output is authorized.
// A motion request MUST NOT energize relays while hardware validation is pending.

enum class PositionValidity : uint8_t {
  INVALID = 0,
  VALID = 1,
};

enum class MotionRequest : uint8_t {
  NONE = 0,
  CW = 1,
  CCW = 2,
  STOP = 3,
};

enum class RelayOutputState : uint8_t {
  OUTPUT_DISABLED = 0,
  OUTPUT_ENABLED = 1,
};

enum class RelayDirection : uint8_t {
  NONE = 0,
  CW = 1,
  CCW = 2,
};

enum class RotorFault : uint8_t {
  NONE = 0,
  ADC_NOT_INITIALIZED = 1,
  ADC_OUT_OF_RANGE = 2,
  ADC_STALE = 3,
  ADC_OVER_VOLTAGE = 4,
  CALIBRATION_MISSING = 5,
  CALIBRATION_INVALID = 6,
  LIMIT_VIOLATION = 7,
  HARDWARE_VALIDATION_PENDING = 8,
  SAFETY_INTERLOCK = 9,
};

struct RotorCalibration {
  uint32_t version = 1;
  bool calibrated = false;
  uint16_t rawNorth = 0;      // ADC raw at configured north/reference
  uint16_t rawEnd = 4095;     // ADC raw at configured end/reference
  float degNorth = 0.0f;      // degrees at rawNorth, usually 0
  float degEnd = 359.0f;      // degrees at rawEnd, e.g. 359/450 depending on rotor
  float offsetDeg = 0.0f;     // user offset applied to computed azimuth
  bool invertDirection = false;
  float minLimitDeg = 0.0f;
  float maxLimitDeg = 359.0f;
  bool wrapEnabled = false;   // true only for rotors whose calibrated range crosses 0
  uint32_t crc32 = 0;         // reserved for persistence integrity
};

struct RotorState {
  // Position / sensor
  PositionValidity positionValid = PositionValidity::INVALID;
  uint16_t adcRaw = 0;
  float adcFiltered = 0.0f;
  uint32_t adcMillivolts = 0;
  float azimuthDeg = 0.0f;
  bool azimuthKnown = false;
  uint32_t lastAdcSampleMs = 0;
  RotorFault fault = RotorFault::NONE;

  // Motion request (intent)
  MotionRequest motionRequest = MotionRequest::NONE;
  uint32_t motionRequestMs = 0;
  uint32_t motionRequestTimeoutMs = 1000;

  // Relay output (physical authorization/output)
  RelayOutputState relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
  RelayDirection relayDirection = RelayDirection::NONE;
  uint32_t lastRelayChangeMs = 0;
  uint32_t reversalDelayMs = 2000;

  // Hardware validation gating
  bool hardwareValidated = false;  // MUST remain false until physical validation
  bool powerControlEnabled = false; // compile/runtime gate; default false

  // Calibration snapshot
  RotorCalibration calibration;
};