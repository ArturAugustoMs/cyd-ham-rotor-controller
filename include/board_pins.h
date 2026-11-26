#pragma once

#include <Arduino.h>

// Board: ESP32-2432S028R "Cheap Yellow Display" (CYD), classic ESP32.
// All pin assignments MUST be validated on the physical board revision before
// connecting external hardware.

// Display (ILI9341) - handled by LovyanGFX autodetect/manual config.
static constexpr int PIN_TFT_MOSI = 13;
static constexpr int PIN_TFT_MISO = 12;
static constexpr int PIN_TFT_SCLK = 14;
static constexpr int PIN_TFT_CS   = 15;
static constexpr int PIN_TFT_DC   = 2;
static constexpr int PIN_TFT_RST  = -1;
static constexpr int PIN_TFT_BL   = 21;

// Touch (XPT2046 resistive) - handled by LovyanGFX touch config.
static constexpr int PIN_TOUCH_CS   = 33;
static constexpr int PIN_TOUCH_IRQ  = 36;  // input-only
static constexpr int PIN_TOUCH_MOSI = 32;
static constexpr int PIN_TOUCH_MISO = 39;  // input-only
static constexpr int PIN_TOUCH_CLK  = 25;

// Rotor interface - candidates, validate physically.
#ifndef ROTOR_RELAY_CW_GPIO
#define ROTOR_RELAY_CW_GPIO 22
#endif
#ifndef ROTOR_RELAY_CCW_GPIO
#define ROTOR_RELAY_CCW_GPIO 27
#endif
#ifndef ROTOR_ADC_GPIO
#define ROTOR_ADC_GPIO 35
#endif

static constexpr uint8_t ROTOR_RELAY_CW_PIN = static_cast<uint8_t>(ROTOR_RELAY_CW_GPIO);
static constexpr uint8_t ROTOR_RELAY_CCW_PIN = static_cast<uint8_t>(ROTOR_RELAY_CCW_GPIO);
static constexpr uint8_t ROTOR_ADC_PIN = static_cast<uint8_t>(ROTOR_ADC_GPIO);

// Relay module is active LOW. HIGH means relay off / safe.
#ifndef ROTOR_RELAYS_ACTIVE_LOW
#define ROTOR_RELAYS_ACTIVE_LOW 1
#endif

#if ROTOR_RELAYS_ACTIVE_LOW
static constexpr uint8_t RELAY_OFF_LEVEL = HIGH;
static constexpr uint8_t RELAY_ON_LEVEL  = LOW;
#else
static constexpr uint8_t RELAY_OFF_LEVEL = LOW;
static constexpr uint8_t RELAY_ON_LEVEL  = HIGH;
#endif

// Safety check: do not allow ADC pin that conflicts with touch/display.
static_assert(ROTOR_ADC_PIN == 35 || ROTOR_ADC_PIN == 34, "ROTOR_ADC_PIN must be ADC1 candidate GPIO34/35; validate board before use.");
static_assert(ROTOR_RELAY_CW_PIN != ROTOR_RELAY_CCW_PIN, "Relay pins must be different.");
static_assert(ROTOR_RELAY_CW_PIN != ROTOR_ADC_PIN, "CW relay pin conflicts with ADC pin.");
static_assert(ROTOR_RELAY_CCW_PIN != ROTOR_ADC_PIN, "CCW relay pin conflicts with ADC pin.");