#include "adc_sensor.h"

#include "app_config.h"
#include "board_pins.h"

namespace {
AdcStatus gStatus;
uint32_t gLastReadMs = 0;
bool gHasFilter = false;
}  // namespace

bool adcSensorInit() {
  gStatus = AdcStatus{};
  gStatus.pin = ROTOR_ADC_PIN;

  // GPIO34/35 are input-only; pinMode is harmless but keep explicit.
  pinMode(ROTOR_ADC_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(ROTOR_ADC_PIN, ADC_11db);  // ~0-3.1V readable range

  // Prime filter.
  uint32_t acc = 0;
  for (int i = 0; i < ADC_SAMPLES_PER_READ; ++i) {
    acc += analogRead(ROTOR_ADC_PIN);
    delayMicroseconds(250);
  }
  uint16_t raw = static_cast<uint16_t>(acc / ADC_SAMPLES_PER_READ);
  gStatus.raw = raw;
  gStatus.filtered = static_cast<float>(raw);
  gStatus.rawMin = raw;
  gStatus.rawMax = raw;
  gStatus.millivolts = analogReadMilliVolts(ROTOR_ADC_PIN);
  gStatus.lastSampleMs = millis();
  gStatus.sampleCount = 1;
  gStatus.initialized = true;
  gStatus.lastError = "";
  gHasFilter = true;
  return true;
}

void adcSensorUpdate(uint32_t nowMs) {
  if (!gStatus.initialized) return;
  if (nowMs - gLastReadMs < ADC_READ_INTERVAL_MS) return;
  gLastReadMs = nowMs;

  uint32_t acc = 0;
  for (int i = 0; i < ADC_SAMPLES_PER_READ; ++i) {
    acc += analogRead(ROTOR_ADC_PIN);
    delayMicroseconds(150);
  }
  uint16_t raw = static_cast<uint16_t>(acc / ADC_SAMPLES_PER_READ);
  uint32_t mv = analogReadMilliVolts(ROTOR_ADC_PIN);

  if (!gHasFilter) {
    gStatus.filtered = raw;
    gHasFilter = true;
  } else {
    gStatus.filtered = (ADC_FILTER_ALPHA * raw) + ((1.0f - ADC_FILTER_ALPHA) * gStatus.filtered);
  }

  gStatus.raw = raw;
  gStatus.millivolts = mv;
  gStatus.lastSampleMs = nowMs;
  gStatus.sampleCount++;
  if (raw < gStatus.rawMin) gStatus.rawMin = raw;
  if (raw > gStatus.rawMax) gStatus.rawMax = raw;
  gStatus.overVoltageWarning = mv >= (ADC_MAX_INPUT_MV - 50);
  if (gStatus.overVoltageWarning) {
    gStatus.lastError = "ADC near/above 3.3V limit";
  } else {
    gStatus.lastError = "";
  }
}

AdcStatus adcSensorGetStatus() { return gStatus; }