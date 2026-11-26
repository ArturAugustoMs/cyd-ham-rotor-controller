#pragma once

#include <Arduino.h>

struct RelayStatus {
  bool initialized = false;
  bool cwOutputLevel = true;   // HIGH=off when active-low
  bool ccwOutputLevel = true;  // HIGH=off when active-low
  bool interlockOk = true;
  bool powerControlEnabled = false;
  uint32_t lastActionMs = 0;
  const char* lastError = "";
};

bool relayInitSafe();
void relayForceSafeState();
void relayDiagnosticsUpdate(uint32_t nowMs);
RelayStatus relayGetStatus();