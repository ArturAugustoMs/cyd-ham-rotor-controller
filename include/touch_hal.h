#pragma once

#include <Arduino.h>

struct TouchPoint {
  bool touched = false;
  int32_t x = 0;
  int32_t y = 0;
  int32_t z = 0;
  uint32_t ms = 0;
};

struct TouchStatus {
  bool initialized = false;
  bool calibrationLoaded = false;
  const char* lastError = "";
};

bool touchInit(const uint16_t cal[8] = nullptr, bool hasCal = false);
bool touchRunCalibration(uint16_t outCal[8]);
void touchApplyCalibration(const uint16_t cal[8]);
TouchPoint touchRead();
TouchStatus touchGetStatus();