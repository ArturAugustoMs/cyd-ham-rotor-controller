#include "relay_hal.h"

#include "app_config.h"
#include "board_pins.h"

namespace {
RelayStatus gStatus;

void writeSafe() {
  digitalWrite(ROTOR_RELAY_CW_PIN, RELAY_OFF_LEVEL);
  digitalWrite(ROTOR_RELAY_CCW_PIN, RELAY_OFF_LEVEL);
  gStatus.cwOutputLevel = digitalRead(ROTOR_RELAY_CW_PIN);
  gStatus.ccwOutputLevel = digitalRead(ROTOR_RELAY_CCW_PIN);
}
}  // namespace

bool relayInitSafe() {
  gStatus = RelayStatus{};
  gStatus.powerControlEnabled = (ROTOR_POWER_CONTROL_ENABLED != 0);

  // Safe boot: set outputs to OFF level before setting pinMode where possible.
  // ESP32 allows digitalWrite before pinMode; then enforce OUTPUT.
  digitalWrite(ROTOR_RELAY_CW_PIN, RELAY_OFF_LEVEL);
  digitalWrite(ROTOR_RELAY_CCW_PIN, RELAY_OFF_LEVEL);
  pinMode(ROTOR_RELAY_CW_PIN, OUTPUT);
  pinMode(ROTOR_RELAY_CCW_PIN, OUTPUT);
  writeSafe();

  const bool cwOff = digitalRead(ROTOR_RELAY_CW_PIN) == RELAY_OFF_LEVEL;
  const bool ccwOff = digitalRead(ROTOR_RELAY_CCW_PIN) == RELAY_OFF_LEVEL;
  gStatus.interlockOk = cwOff && ccwOff;
  gStatus.initialized = cwOff && ccwOff;
  gStatus.lastActionMs = millis();
  if (!gStatus.initialized) {
    gStatus.lastError = "Relay pins not in safe OFF state";
  } else {
    gStatus.lastError = "";
  }
  return gStatus.initialized;
}

void relayForceSafeState() {
  if (!gStatus.initialized) return;
  writeSafe();
  gStatus.interlockOk = (gStatus.cwOutputLevel == RELAY_OFF_LEVEL) && (gStatus.ccwOutputLevel == RELAY_OFF_LEVEL);
  gStatus.lastActionMs = millis();
}

void relayDiagnosticsUpdate(uint32_t nowMs) {
  (void)nowMs;
  // First delivery: NEVER energize relays. Only enforce safe state.
  // RELAY_DIAG_PULSE_MS is intentionally ignored unless power control is
  // explicitly enabled in a future validated phase.
  if (gStatus.initialized) {
    relayForceSafeState();
  }
}

RelayStatus relayGetStatus() { return gStatus; }