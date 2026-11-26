#pragma once

#include "rotor_types.h"

namespace rotor_logic {

struct SafetyInputs {
  uint32_t nowMs = 0;
  bool estop = false;
  bool positionValid = false;
  bool calibrationValid = false;
  bool hardwareValidated = false;
  bool powerControlEnabled = false;
  MotionRequest requestedMotion = MotionRequest::NONE;
  float currentAzimuthDeg = 0.0f;
  bool atCwLimit = false;
  bool atCcwLimit = false;
  uint32_t motionTimeoutMs = 1000;
  uint32_t reversalDelayMs = 2000;
};

struct SafetyDecision {
  RelayDirection relayDirection = RelayDirection::NONE;
  RelayOutputState relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
  MotionRequest effectiveMotionRequest = MotionRequest::NONE;
  RotorFault fault = RotorFault::NONE;
  bool stateChanged = false;
};

// Pure state machine: updates RotorState based on inputs.
// CRITICAL: never enables relay output unless hardwareValidated AND powerControlEnabled.
// Motion request may be tracked, but physical output remains disabled when gated.
SafetyDecision evaluateSafety(RotorState& state, const SafetyInputs& in);

}  // namespace rotor_logic