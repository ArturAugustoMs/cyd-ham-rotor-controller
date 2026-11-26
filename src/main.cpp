#include <Arduino.h>

#include "app_config.h"
#include "calibration_manager.h"
#include "config_store.h"
#include "diagnostics.h"
#include "display_hal.h"
#include "network_manager.h"
#include "rotor_controller.h"
#include "touch_hal.h"
#include "ui_controller.h"
#include "web_server.h"

namespace {
uint32_t gBootMs = 0;
RotorController gRotor;
NetworkManager gNet;
RotorWebServer gWeb;
UiController gUi;
CalibrationManager gCal;
config_store::StoredConfig gCfg;

void printBootBanner() {
  Serial.println();
  Serial.println(F("=============================================="));
  Serial.printf("%s v%s (%s)\n", APP_NAME, APP_VERSION, BUILD_ENV_NAME);
  Serial.println(F("PHASE 4: display UI + touch deadman (intent only)"));
  Serial.printf("ROTOR POWER CONTROL: %s\n", ROTOR_POWER_CONTROL_ENABLED ? "ENABLED" : "DISABLED");
  Serial.println(F("GPIO35 ADC CANDIDATE ONLY - physical validation pending."));
  Serial.println(F("Motion request must NEVER energize relays while validation pending."));
  Serial.println(F("=============================================="));
}
}  // namespace

void setup() {
  Serial.begin(SERIAL_BAUD);
  uint32_t start = millis();
  while (!Serial && (millis() - start) < 2500) {
    delay(10);
  }
  gBootMs = millis();
  printBootBanner();

  const bool displayOk = displayInit();
  Serial.printf("[BOOT] display init: %s\n", displayOk ? "OK" : "FAIL");
  if (displayOk) displayDrawBootScreen("Initializing...");

  config_store::begin();
  config_store::load(gCfg);
  Serial.printf("[BOOT] config: %s\n", config_store::safeSummary(gCfg).c_str());

  const bool touchOk = touchInit(gCfg.touchCal, gCfg.touchCalibrated);
  Serial.printf("[BOOT] touch init: %s cal=%s\n", touchOk ? "OK" : "FAIL", gCfg.touchCalibrated ? "YES" : "NO");

  const bool rotorOk = gRotor.begin();
  Serial.printf("[BOOT] rotor controller init: %s\n", rotorOk ? "OK" : "FAIL");

  const bool netOk = gNet.begin(gCfg);
  Serial.printf("[BOOT] network init: %s ip=%s\n", netOk ? "OK" : "FAIL", gNet.ipString().c_str());

  gCal.begin(&gRotor, &gCfg);
  const bool webOk = gWeb.begin(&gRotor, &gNet, &gCfg, &gCal);
  Serial.printf("[BOOT] web init: %s\n", webOk ? "OK" : "FAIL");

  gUi.begin(&gRotor, &gCfg, &gCal);
  diagnosticsInit(&gRotor); // serial diagnostics still active

  Serial.printf("[BOOT] setup complete in %lu ms\n", (unsigned long)(millis() - gBootMs));
}

void loop() {
  const uint32_t now = millis();

  // Central controller: ADC + safety + relay enforcement (safe OFF when gated).
  gRotor.update(now);
  gNet.update(now);
  gWeb.update(now);

  if (gWeb.consumeTouchCalibrationRequest()) {
    uint16_t cal[8];
    Serial.println("[UI] Touch calibration requested via web");
    if (touchRunCalibration(cal)) {
      for (int i=0;i<8;++i) gCfg.touchCal[i]=cal[i];
      gCfg.touchCalibrated = true;
      config_store::save(gCfg);
      touchApplyCalibration(cal);
      Serial.println("[UI] Touch calibration saved");
    } else {
      Serial.println("[UI] Touch calibration failed");
    }
  }

  gUi.update(now);          // touch deadman issues MOTION_REQUESTED only
  // diagnosticsPrintSerial(now); // disable serial spam during display debugging
  delay(5);
}