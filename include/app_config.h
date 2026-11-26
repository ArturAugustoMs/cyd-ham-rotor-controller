#pragma once

// Central application configuration.
// Keep this file free of hardware-specific side effects.

#ifndef APP_NAME
#define APP_NAME "CYD-HAM-ROTOR-CONTROLLER"
#endif

#ifndef APP_VERSION
#define APP_VERSION "0.1.0-dev"
#endif

#ifndef BUILD_ENV_NAME
#define BUILD_ENV_NAME "unknown"
#endif

// Safety: power control must remain disabled until GPIO mapping and safety
// logic are validated on the physical board without motor load.
#ifndef ROTOR_POWER_CONTROL_ENABLED
#define ROTOR_POWER_CONTROL_ENABLED 0
#endif

#ifndef ROTOR_SAFE_BOOT
#define ROTOR_SAFE_BOOT 1
#endif

// Feature toggles for first delivery.
#define FEATURE_DISPLAY_DIAGNOSTICS 1
#define FEATURE_TOUCH_DIAGNOSTICS 1
#define FEATURE_ADC_DIAGNOSTICS 1
#define FEATURE_RELAY_GPIO_DIAGNOSTICS 1

// ADC configuration.
#define ADC_SAMPLES_PER_READ 16
#define ADC_READ_INTERVAL_MS 100
#define ADC_FILTER_ALPHA 0.20f
#define ADC_MAX_INPUT_MV 3300

// Relay diagnostic configuration. No motor movement commands are emitted.
#define RELAY_DIAG_PULSE_MS 0  // 0 = never pulse; keep safe HIGH.
#define RELAY_DIAG_INTERVAL_MS 5000

// UI / diagnostics.
#define DIAG_REFRESH_MS 250
#define SERIAL_BAUD 115200