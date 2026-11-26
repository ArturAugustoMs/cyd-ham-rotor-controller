#include <unity.h>
#include "safety_state_machine.h"

using namespace rotor_logic;

static SafetyInputs baseInputs(uint32_t nowMs) {
  SafetyInputs in;
  in.nowMs = nowMs;
  in.estop = false;
  in.positionValid = true;
  in.calibrationValid = true;
  in.hardwareValidated = false;     // pending by default
  in.powerControlEnabled = false;   // disabled by default
  in.requestedMotion = MotionRequest::NONE;
  in.currentAzimuthDeg = 180.0f;
  in.atCwLimit = false;
  in.atCcwLimit = false;
  in.motionTimeoutMs = 1000;
  in.reversalDelayMs = 2000;
  return in;
}

void test_safety_reversal_delay() {
  RotorState s;
  s.hardwareValidated = true;
  s.powerControlEnabled = true;
  s.relayOutputEnabled = RelayOutputState::OUTPUT_ENABLED;
  s.relayDirection = RelayDirection::CW;
  s.motionRequest = MotionRequest::CW;
  s.lastRelayChangeMs = 0;

  SafetyInputs in = baseInputs(1000);
  in.hardwareValidated = true;
  in.powerControlEnabled = true;
  in.requestedMotion = MotionRequest::CCW; // request reversal

  evaluateSafety(s, in);
  TEST_ASSERT_EQUAL((int)RelayOutputState::OUTPUT_DISABLED, (int)s.relayOutputEnabled);
  TEST_ASSERT_EQUAL((int)RelayDirection::NONE, (int)s.relayDirection);
  TEST_ASSERT_EQUAL((int)MotionRequest::CCW, (int)s.motionRequest);

  // Before delay expires, still blocked
  in.nowMs = 2500;
  in.requestedMotion = MotionRequest::CCW;
  evaluateSafety(s, in);
  TEST_ASSERT_EQUAL((int)RelayOutputState::OUTPUT_DISABLED, (int)s.relayOutputEnabled);

  // After delay, may energize because hardware validated + power enabled
  in.nowMs = 3100;
  in.requestedMotion = MotionRequest::CCW;
  evaluateSafety(s, in);
  TEST_ASSERT_EQUAL((int)RelayOutputState::OUTPUT_ENABLED, (int)s.relayOutputEnabled);
  TEST_ASSERT_EQUAL((int)RelayDirection::CCW, (int)s.relayDirection);
}

void test_safety_motion_request_does_not_energize_when_not_validated() {
  RotorState s;
  SafetyInputs in = baseInputs(100);
  in.requestedMotion = MotionRequest::CW;
  in.hardwareValidated = false;
  in.powerControlEnabled = false;

  evaluateSafety(s, in);

  // Intent may be tracked
  TEST_ASSERT_EQUAL((int)MotionRequest::CW, (int)s.motionRequest);
  // Physical output MUST remain disabled
  TEST_ASSERT_EQUAL((int)RelayOutputState::OUTPUT_DISABLED, (int)s.relayOutputEnabled);
  TEST_ASSERT_EQUAL((int)RelayDirection::NONE, (int)s.relayDirection);
  TEST_ASSERT_EQUAL((int)RotorFault::HARDWARE_VALIDATION_PENDING, (int)s.fault);

  // Even if hardwareValidated true but powerControlEnabled false, still disabled
  in.nowMs = 200;
  in.hardwareValidated = true;
  in.powerControlEnabled = false;
  in.requestedMotion = MotionRequest::CW;
  evaluateSafety(s, in);
  TEST_ASSERT_EQUAL((int)MotionRequest::CW, (int)s.motionRequest);
  TEST_ASSERT_EQUAL((int)RelayOutputState::OUTPUT_DISABLED, (int)s.relayOutputEnabled);

  // Even if both true in state but build/runtime gate says no, still disabled
  in.nowMs = 300;
  in.hardwareValidated = false;
  in.powerControlEnabled = true;
  in.requestedMotion = MotionRequest::CW;
  evaluateSafety(s, in);
  TEST_ASSERT_EQUAL((int)RelayOutputState::OUTPUT_DISABLED, (int)s.relayOutputEnabled);
}