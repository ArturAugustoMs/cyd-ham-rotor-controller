#pragma once

#include <Arduino.h>
#include "rotor_controller.h"

#include "config_store.h"
#include "calibration_manager.h"

class UiController {
 public:
  void begin(RotorController* rotor, config_store::StoredConfig* cfg, CalibrationManager* cal);
  void update(uint32_t nowMs);

 private:
  enum class Screen { MAIN, INFO, SETUP };
  void drawMainStatic();
  void drawInfoStatic();
  void drawSetupStatic();
  void drawMainDynamic(uint32_t nowMs);
  void drawInfoDynamic(uint32_t nowMs);
  void drawSetupDynamic(uint32_t nowMs);
  void handleTouch(uint32_t nowMs);
  bool hit(int16_t x, int16_t y, int16_t rx, int16_t ry, int16_t rw, int16_t rh);
  void drawCompass(int16_t cx, int16_t cy, int16_t r, float az, bool valid);

  RotorController* rotor_ = nullptr;
  config_store::StoredConfig* cfg_ = nullptr;
  CalibrationManager* cal_ = nullptr;
  Screen screen_ = Screen::MAIN;
  bool staticDrawn_ = false;
  uint32_t lastDrawMs_ = 0;
  uint32_t lastTouchMs_ = 0;
  bool wasTouched_ = false;
  MotionRequest touchMotion_ = MotionRequest::NONE;
  int8_t setupPage_ = 0; // 0=cal/actions, 1=limits/offset
};