#include "diagnostics.h"

#include <LovyanGFX.hpp>
#include "app_config.h"
#include "board_pins.h"
#include "display_hal.h"
#include "rotor_controller.h"
#include "touch_hal.h"

extern LGFX_Device& displayGetDevice();

namespace {
RotorController* gRotor = nullptr;
uint32_t gLastDrawMs = 0;
uint32_t gLastSerialMs = 0;
bool gStaticDrawn = false;

const char* posValidText(PositionValidity v) { return v == PositionValidity::VALID ? "VALID" : "INVALID"; }
const char* motionText(MotionRequest m) {
  switch (m) {
    case MotionRequest::CW: return "CW";
    case MotionRequest::CCW: return "CCW";
    case MotionRequest::STOP: return "STOP";
    default: return "NONE";
  }
}
const char* relayOutText(RelayOutputState s) { return s == RelayOutputState::OUTPUT_ENABLED ? "ENABLED" : "DISABLED"; }
const char* relayDirText(RelayDirection d) {
  switch (d) {
    case RelayDirection::CW: return "CW";
    case RelayDirection::CCW: return "CCW";
    default: return "NONE";
  }
}
const char* faultText(RotorFault f) {
  switch (f) {
    case RotorFault::ADC_NOT_INITIALIZED: return "ADC_INIT";
    case RotorFault::ADC_OUT_OF_RANGE: return "ADC_RANGE";
    case RotorFault::ADC_STALE: return "ADC_STALE";
    case RotorFault::ADC_OVER_VOLTAGE: return "ADC_OV";
    case RotorFault::CALIBRATION_MISSING: return "CAL_MISS";
    case RotorFault::CALIBRATION_INVALID: return "CAL_BAD";
    case RotorFault::LIMIT_VIOLATION: return "LIMIT";
    case RotorFault::HARDWARE_VALIDATION_PENDING: return "HW_PENDING";
    case RotorFault::SAFETY_INTERLOCK: return "INTERLOCK";
    default: return "NONE";
  }
}

void drawStatic() {
  auto& d = displayGetDevice();
  d.fillScreen(TFT_BLACK);
  d.setTextSize(1);
  d.setTextColor(TFT_CYAN, TFT_BLACK);
  d.setCursor(6, 4); d.print(APP_NAME);
  d.setTextColor(TFT_SILVER, TFT_BLACK);
  d.setCursor(6, 16); d.printf("v%s %s  GPIO35=ADC CANDIDATE", APP_VERSION, BUILD_ENV_NAME);
  d.drawFastHLine(0, 28, d.width(), TFT_DARKGREY);
  d.setTextColor(TFT_ORANGE, TFT_BLACK);
  d.setCursor(6, 32); d.print("PWR DISABLED | NO RELAY ENERGIZE | HW VALIDATION PENDING");

  d.setTextColor(TFT_SILVER, TFT_BLACK);
  int y = 48;
  const int step = 12;
  d.setCursor(6, y); d.print("Position:"); y += step;
  d.setCursor(6, y); d.print("Azimuth:"); y += step;
  d.setCursor(6, y); d.print("ADC raw/filt/mV:"); y += step;
  d.setCursor(6, y); d.print("MOTION_REQUESTED:"); y += step;
  d.setCursor(6, y); d.print("RELAY_OUTPUT_EN:"); y += step;
  d.setCursor(6, y); d.print("Relay dir:"); y += step;
  d.setCursor(6, y); d.print("HW valid/Pwr en:"); y += step;
  d.setCursor(6, y); d.print("Fault:"); y += step;
  d.setCursor(6, y); d.print("Calib:"); y += step;
  d.setCursor(6, y); d.print("Touch:"); y += step;
  d.drawFastHLine(0, 222, d.width(), TFT_DARKGREY);
  d.setCursor(6, 228);
  d.setTextColor(TFT_DARKGREY, TFT_BLACK);
  d.print("Validate GPIO35/22/27 on physical board before power control.");
  gStaticDrawn = true;
}

void drawValue(int16_t x, int16_t y, const String& value, uint16_t color = TFT_WHITE) {
  auto& d = displayGetDevice();
  d.fillRect(x, y - 1, 240, 10, TFT_BLACK);
  d.setCursor(x, y);
  d.setTextColor(color, TFT_BLACK);
  d.print(value);
}
}  // namespace

void diagnosticsInit(RotorController* rotor) {
  gRotor = rotor;
  gStaticDrawn = false;
  gLastDrawMs = 0;
  gLastSerialMs = 0;
}

void diagnosticsUpdate(uint32_t nowMs) {
  if (!gStaticDrawn) drawStatic();
  if (nowMs - gLastDrawMs < DIAG_REFRESH_MS) return;
  gLastDrawMs = nowMs;
  if (!gRotor) return;

  const auto& s = gRotor->state();
  const auto tp = touchRead();
  int y = 48;
  const int step = 12;
  drawValue(150, y, posValidText(s.positionValid), s.positionValid == PositionValidity::VALID ? TFT_GREEN : TFT_RED); y += step;
  drawValue(150, y, s.azimuthKnown ? String(s.azimuthDeg, 1) + " deg" : "--.- deg", s.azimuthKnown ? TFT_CYAN : TFT_DARKGREY); y += step;
  drawValue(150, y, String(s.adcRaw) + " / " + String(s.adcFiltered, 1) + " / " + String(s.adcMillivolts) + "mV", TFT_WHITE); y += step;
  drawValue(150, y, motionText(s.motionRequest), s.motionRequest == MotionRequest::NONE ? TFT_DARKGREY : TFT_YELLOW); y += step;
  drawValue(150, y, relayOutText(s.relayOutputEnabled), s.relayOutputEnabled == RelayOutputState::OUTPUT_ENABLED ? TFT_RED : TFT_GREEN); y += step;
  drawValue(150, y, relayDirText(s.relayDirection), s.relayDirection == RelayDirection::NONE ? TFT_GREEN : TFT_RED); y += step;
  drawValue(150, y, String(s.hardwareValidated ? "YES" : "NO") + " / " + String(s.powerControlEnabled ? "YES" : "NO"), (!s.hardwareValidated || !s.powerControlEnabled) ? TFT_GREEN : TFT_RED); y += step;
  drawValue(150, y, faultText(s.fault), s.fault == RotorFault::NONE ? TFT_GREEN : TFT_ORANGE); y += step;
  drawValue(150, y, String(s.calibration.calibrated ? "YES" : "NO") + " v" + String(s.calibration.version), s.calibration.calibrated ? TFT_GREEN : TFT_ORANGE); y += step;
  drawValue(150, y, tp.touched ? "x=" + String(tp.x) + " y=" + String(tp.y) : "no touch", tp.touched ? TFT_YELLOW : TFT_DARKGREY);
}

void diagnosticsPrintSerial(uint32_t nowMs) {
  if (nowMs - gLastSerialMs < 2000) return;
  gLastSerialMs = nowMs;
  if (!gRotor) return;
  const auto& s = gRotor->state();
  const auto tp = touchRead();
  Serial.println();
  Serial.println(F("[DIAG] CYD HAM Rotor Controller"));
  Serial.printf("[STATE] pos=%s az=%.1f known=%s raw=%u filt=%.1f mv=%lu\n",
                posValidText(s.positionValid), s.azimuthDeg, s.azimuthKnown ? "YES" : "NO",
                s.adcRaw, s.adcFiltered, (unsigned long)s.adcMillivolts);
  Serial.printf("[STATE] MOTION_REQUESTED=%s RELAY_OUTPUT_ENABLED=%s dir=%s fault=%s\n",
                motionText(s.motionRequest), relayOutText(s.relayOutputEnabled), relayDirText(s.relayDirection), faultText(s.fault));
  Serial.printf("[GATE] hw_validated=%s power_enabled=%s gpio_adc=%u gpio_cw=%u gpio_ccw=%u\n",
                s.hardwareValidated ? "YES" : "NO", s.powerControlEnabled ? "YES" : "NO",
                ROTOR_ADC_PIN, ROTOR_RELAY_CW_PIN, ROTOR_RELAY_CCW_PIN);
  Serial.printf("[TOUCH] %s x=%ld y=%ld\n", tp.touched ? "TOUCH" : "idle", (long)tp.x, (long)tp.y);
}