#pragma once

#include <Arduino.h>

struct AdcStatus {
  bool initialized = false;
  uint8_t pin = 0;
  uint16_t raw = 0;
  uint16_t rawMin = 4095;
  uint16_t rawMax = 0;
  float filtered = 0.0f;
  uint32_t millivolts = 0;
  uint32_t lastSampleMs = 0;
  uint32_t sampleCount = 0;
  bool overVoltageWarning = false;
  const char* lastError = "";
};

bool adcSensorInit();
void adcSensorUpdate(uint32_t nowMs);
AdcStatus adcSensorGetStatus();