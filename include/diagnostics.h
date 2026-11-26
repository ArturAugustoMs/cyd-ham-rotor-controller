#pragma once

#include <Arduino.h>

class RotorController;

void diagnosticsInit(RotorController* rotor);
void diagnosticsUpdate(uint32_t nowMs);
void diagnosticsPrintSerial(uint32_t nowMs);