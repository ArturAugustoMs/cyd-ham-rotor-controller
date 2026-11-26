#include "safety_state_machine.h"

namespace rotor_logic {

static bool isMotion(RelayDirection dir) { return dir == RelayDirection::CW || dir == RelayDirection::CCW; }

SafetyDecision evaluateSafety(RotorState& state, const SafetyInputs& in) {
  SafetyDecision d;
  d.relayDirection = state.relayDirection;
  d.relayOutputEnabled = state.relayOutputEnabled;
  d.effectiveMotionRequest = state.motionRequest;
  d.fault = state.fault;

  // Update state snapshot inputs.
  state.positionValid = in.positionValid ? PositionValidity::VALID : PositionValidity::INVALID;
  state.azimuthDeg = in.currentAzimuthDeg;
  state.motionRequestTimeoutMs = in.motionTimeoutMs;
  state.reversalDelayMs = in.reversalDelayMs;
  state.hardwareValidated = in.hardwareValidated;
  state.powerControlEnabled = in.powerControlEnabled;

  const bool hardGate = !in.hardwareValidated || !in.powerControlEnabled;
  if (hardGate) {
    state.fault = RotorFault::HARDWARE_VALIDATION_PENDING;
  }

  // Emergency stop overrides everything.
  if (in.estop) {
    state.motionRequest = MotionRequest::STOP;
    state.relayDirection = RelayDirection::NONE;
    state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
    state.fault = hardGate ? RotorFault::HARDWARE_VALIDATION_PENDING : RotorFault::SAFETY_INTERLOCK;
  } else {
    // Apply requested motion intent.
    if (in.requestedMotion != MotionRequest::NONE) {
      if (state.motionRequest != in.requestedMotion) {
        state.motionRequestMs = in.nowMs;
      }
      state.motionRequest = in.requestedMotion;
    }

    // Timeout for active motion requests.
    if ((state.motionRequest == MotionRequest::CW || state.motionRequest == MotionRequest::CCW) &&
        in.motionTimeoutMs > 0 && (in.nowMs - state.motionRequestMs) > in.motionTimeoutMs) {
      state.motionRequest = MotionRequest::STOP;
      state.fault = hardGate ? RotorFault::HARDWARE_VALIDATION_PENDING : RotorFault::SAFETY_INTERLOCK;
    }

    // STOP request clears motion intent and output.
    if (state.motionRequest == MotionRequest::STOP) {
      state.relayDirection = RelayDirection::NONE;
      state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
    }

    // Validate preconditions for movement.
    bool canMove = (state.motionRequest == MotionRequest::CW || state.motionRequest == MotionRequest::CCW);
    if (canMove && !in.positionValid) {
      canMove = false;
      state.fault = RotorFault::ADC_NOT_INITIALIZED;
      state.motionRequest = MotionRequest::STOP;
      state.relayDirection = RelayDirection::NONE;
      state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
    }
    if (canMove && !in.calibrationValid) {
      canMove = false;
      state.fault = RotorFault::CALIBRATION_INVALID;
      state.motionRequest = MotionRequest::STOP;
      state.relayDirection = RelayDirection::NONE;
      state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
    }
    if (canMove && state.motionRequest == MotionRequest::CW && in.atCwLimit) {
      canMove = false;
      state.fault = RotorFault::LIMIT_VIOLATION;
      state.motionRequest = MotionRequest::STOP;
      state.relayDirection = RelayDirection::NONE;
      state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
    }
    if (canMove && state.motionRequest == MotionRequest::CCW && in.atCcwLimit) {
      canMove = false;
      state.fault = RotorFault::LIMIT_VIOLATION;
      state.motionRequest = MotionRequest::STOP;
      state.relayDirection = RelayDirection::NONE;
      state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
    }

    if (canMove) {
      const RelayDirection requestedDir = (state.motionRequest == MotionRequest::CW) ? RelayDirection::CW : RelayDirection::CCW;

      // Enforce reversal delay: if changing direction, force OFF for delay window.
      if (isMotion(state.relayDirection) && state.relayDirection != requestedDir) {
        state.relayDirection = RelayDirection::NONE;
        state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
        state.lastRelayChangeMs = in.nowMs;
      }

      const bool reversalBlocked = (state.relayDirection == RelayDirection::NONE) && state.lastRelayChangeMs != 0 &&
                                   (in.nowMs - state.lastRelayChangeMs) < in.reversalDelayMs &&
                                   (requestedDir == RelayDirection::CW || requestedDir == RelayDirection::CCW) &&
                                   (state.motionRequest == MotionRequest::CW || state.motionRequest == MotionRequest::CCW);

      if (reversalBlocked) {
        state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
        state.relayDirection = RelayDirection::NONE;
      } else {
        // CRITICAL GATE: request can exist, but output cannot be enabled unless
        // hardware is validated and power control explicitly enabled.
        if (hardGate) {
          state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
          state.relayDirection = RelayDirection::NONE;
          state.fault = RotorFault::HARDWARE_VALIDATION_PENDING;
        } else {
          if (state.relayDirection != requestedDir || state.relayOutputEnabled != RelayOutputState::OUTPUT_ENABLED) {
            state.lastRelayChangeMs = in.nowMs;
          }
          state.relayDirection = requestedDir;
          state.relayOutputEnabled = RelayOutputState::OUTPUT_ENABLED;
          state.fault = RotorFault::NONE;
        }
      }
    } else if (state.motionRequest == MotionRequest::NONE) {
      // Idle: keep outputs off.
      state.relayDirection = RelayDirection::NONE;
      state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
      if (!hardGate && state.fault == RotorFault::HARDWARE_VALIDATION_PENDING) {
        state.fault = RotorFault::NONE;
      }
    }
  }

  // Final invariant: no simultaneous CW/CCW possible by representation; ensure output disabled on hard gate.
  if (hardGate) {
    state.relayOutputEnabled = RelayOutputState::OUTPUT_DISABLED;
    state.relayDirection = RelayDirection::NONE;
    if (state.fault == RotorFault::NONE) state.fault = RotorFault::HARDWARE_VALIDATION_PENDING;
  }

  d.relayDirection = state.relayDirection;
  d.relayOutputEnabled = state.relayOutputEnabled;
  d.effectiveMotionRequest = state.motionRequest;
  d.fault = state.fault;
  d.stateChanged = true;
  return d;
}

}  // namespace rotor_logic