#pragma once

#include <Arduino.h>

struct DisplayStatus {
  bool initialized = false;
  uint16_t width = 0;
  uint16_t height = 0;
  uint8_t rotation = 1;
  const char* driver = "unknown";
  const char* lastError = "";
};

bool displayInit();
void displaySetBacklight(uint8_t brightness);
void displayDrawBootScreen(const char* msg);
void displayDrawDiagnostics();
DisplayStatus displayGetStatus();