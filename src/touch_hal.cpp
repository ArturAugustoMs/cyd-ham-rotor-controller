#include "touch_hal.h"

#include <LovyanGFX.hpp>
#include "board_pins.h"

extern LGFX_Device& displayGetDevice();

namespace {
TouchStatus gStatus;
TouchPoint gLastPoint;
}  // namespace

bool touchInit(const uint16_t cal[8], bool hasCal) {
  gStatus.initialized = true;  // Touch is configured as part of LovyanGFX panel.
  gStatus.calibrationLoaded = false;
  gStatus.lastError = "";
  if (hasCal && cal) {
    displayGetDevice().setTouchCalibrate(const_cast<uint16_t*>(cal));
    gStatus.calibrationLoaded = true;
  }
  return true;
}

bool touchRunCalibration(uint16_t outCal[8]) {
  if (!gStatus.initialized || !outCal) return false;
  auto& d = displayGetDevice();
  d.fillScreen(TFT_BLACK);
  d.setTextColor(TFT_WHITE, TFT_BLACK);
  d.setTextDatum(textdatum_t::middle_center);
  d.drawString("Touch calibration", d.width() / 2, 20);
  d.drawString("Tap the corners as indicated", d.width() / 2, 40);
  d.setTextDatum(textdatum_t::top_left);
  // LovyanGFX fills calibration params into array
  d.calibrateTouch(outCal, TFT_WHITE, TFT_BLACK, 10);
  gStatus.calibrationLoaded = true;
  return true;
}

void touchApplyCalibration(const uint16_t cal[8]) {
  if (!cal) return;
  displayGetDevice().setTouchCalibrate(const_cast<uint16_t*>(cal));
  gStatus.calibrationLoaded = true;
}

TouchPoint touchRead() {
  TouchPoint p;
  p.ms = millis();
  if (!gStatus.initialized) {
    gStatus.lastError = "Touch not initialized";
    return p;
  }

  lgfx::touch_point_t tp;
  bool touched = displayGetDevice().getTouch(&tp);
  if (touched) {
    p.touched = true;
    p.x = tp.x;
    p.y = tp.y;
    p.z = 0;
    gLastPoint = p;
  } else {
    gLastPoint.touched = false;
    gLastPoint.ms = p.ms;
  }
  return gLastPoint;
}

TouchStatus touchGetStatus() { return gStatus; }