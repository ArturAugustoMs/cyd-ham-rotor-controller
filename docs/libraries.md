# Libraries and Dependency Decisions

## Selected stack (first delivery)

| Component | Library | Pinned version | Role | Why | Source |
|---|---|---:|---|---|---|
| Platform | `espressif32` | `6.9.0` | PlatformIO platform / toolchain | Conservative, stable for classic ESP32 + CYD; avoids first-pass instability while validating hardware | PlatformIO espressif32 releases/docs |
| Framework | Arduino (via platform) | platform-bundled | ESP32 runtime | Familiar, compatible with LovyanGFX and ESP32Async stack | PlatformIO |
| Display/Touch | `lovyan03/LovyanGFX` | `1.2.7` | ILI9341 + XPT2046 | Single stack for display/touch, good CYD support, autodetect/manual config, fix for ESP32 core 3.2.0 issue in 1.2.7 | LovyanGFX README/issues/releases |
| Async TCP | `ESP32Async/AsyncTCP` | `3.4.10` | Async TCP backend | Required by ESP32Async web server; maintained ESP32Async org | ESP32Async/AsyncTCP, PlatformIO registry |
| HTTP/WS server | `ESP32Async/ESPAsyncWebServer` | `3.10.3` | HTTP + WebSocket | Maintained successor ecosystem; avoids obsolete me-no-dev fork | ESP32Async/ESPAsyncWebServer docs/registry |
| JSON | `bblanchon/ArduinoJson` | `7.4.3` | WS/API payloads | Stable, widely used, explicit memory control | ArduinoJson |

## Alternatives considered

| Area | Alternative | Reason not selected now |
|---|---|---|
| Display | TFT_eSPI | Requires User_Setup/build flags management; more friction for CYD variants; LovyanGFX has cleaner code-based config |
| Touch | XPT2046_Touchscreen + TFT_eSPI | Separate stack; OK, but LovyanGFX unifies display/touch |
| Web server | me-no-dev/ESPAsyncWebServer | Obsolete/unmaintained for current cores |
| Web server | mathieucarbou/ESPAsyncWebServer | Project moved to ESP32Async org; use ESP32Async packages directly |
| Platform | espressif32 8.x / Arduino core 3.x | Viable with LovyanGFX 1.2.7+, but first hardware bring-up prioritizes conservative stability; plan a controlled upgrade after tests |

## Version pinning policy

- Pin exact versions in `platformio.ini`.
- Change one dependency at a time.
- After any version change, run: build, display init, touch read, ADC read, relay-safe boot test.
- Record results in `docs/testing.md`.

## Known compatibility notes

- LovyanGFX < 1.2.7 had CYD autodetect/runtime issues on ESP32 Arduino core 3.2.0 (issue #693). 1.2.7 includes fix.
- `lib_compat_mode = strict` and `lib_ldf_mode = chain` are required by ESP32Async stack.
- AsyncTCP/ESPAsyncWebServer must come from ESP32Async organization, not obsolete forks.
- For final web UI phase, confirm whether to embed assets in PROGMEM or serve from LittleFS; current partition is `min_spiffs.csv` and filesystem set to LittleFS.