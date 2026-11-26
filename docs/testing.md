# Testing - CYD HAM Rotor Controller

## Scope

First delivery validates bring-up and safe diagnostics only. **No rotor power control.**

## Build / dependency install

| Date | Env | Command | Result | Notes |
|---|---|---|---|---|
| 2026-11-22 | `cyd` | `pio pkg install -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | LovyanGFX 1.2.7, AsyncTCP 3.4.10, ESPAsyncWebServer 3.10.3, ArduinoJson 7.4.3 resolved |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 1 diagnostics build |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 2: RotorState/config_store/safety/ADC calibration logic integrated; RAM 7.3%, Flash 19.6% |
| 2026-11-22 | `native` | `pio test -d C:\Users\Artur\cyd-ham-rotor-controller -e native` | BLOCKED | Host has no gcc/g++/native toolchain; tests authored, not executed |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 3: WiFi AP/STA, AsyncWebServer+WebSocket `/ws`, state broadcast, heartbeat timeout, STOP on disconnect, session lock; no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 4: LovyanGFX UI, compass/azimuth, 3-state display, touch deadman CW/CCW issues MOTION_REQUESTED only, release/leave => STOP; no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 5 start: config schema v2, CalibrationManager (capture north/end, limits, offset, persist NVS), /api/config read, web status has calibrated; still no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 5: /api/config POST (no password logging), /api/calibration/capture_north|end|save|clear; hardwareValidated cannot be set true via API; build OK |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 6 start: config schema v3 touch cal persisted; touchInit applies cal; /api/reboot; web server wiring for cal manager; build OK; no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 7: web UI upgraded (config/calibration/reboot), WS deadman preserved, API config/calibration endpoints, password never logged/exposed; build OK |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 7: web-triggered touch calibration endpoint + main-loop apply/save to NVS; build OK; still no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 8: display SETUP screen (CAP NORTH/END/SAVE/CLEAR), first-boot opens SETUP when wifi not configured, touch deadman preserved; build OK; no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 9: web calibration set endpoint/UI for offset/limits/wrap/invert; config POST keeps password non-logged; build OK; no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 10: config POST sanitizes text fields, clamps safety timeouts, rejects hardwareValidated=true via API; build OK; no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 11: WS hardening - payload size limit, per-client command rate limit, bad_json/bad_dir/rate_limited acks; STOP/disconnect behavior preserved; build OK |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 12: web-first setup banner when wifi not configured; AP/setup guidance surfaced in UI; build OK; no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 13: display SETUP adds INV/WRAP toggles and live calibration/status; touch intent only; build OK; no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 14: display SETUP gains LIMITS page (offset/min/max/wrap/reset/save) and web has touch-calibrate button; build OK; no relay energize |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 15: explicit `/api/hardware/validate` requires confirmPhysicalValidation; sets hardwareValidated only, never enables power compile gate; build OK |
| 2026-11-22 | `cyd` | `pio run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd` | PASS | Phase 16: docs/readme updated for current scope, bench checklist present; build remains green; no relay energize |

## Bench validation checklist (NO MOTOR / NO POWER LOAD)

### Mandatory pre-checks
- [ ] Confirm CYD exact revision (ESP32-2432S028R or variant) and document silkscreen/photo.
- [ ] Keep `ROTOR_POWER_CONTROL_ENABLED=0` and `hardwareValidated=false`.
- [ ] Do not connect rotor motor, brake, or contactor loads. Use meter/LED indicators only.
- [ ] Confirm relay module is active LOW; input HIGH = OFF.
- [ ] Verify ADC conditioning: GPIO35 never exceeds 3.3V at any rotor position.

### Bring-up
- [ ] Flash `cyd` build; boot stable; serial shows safe boot banner.
- [ ] GPIO22/27 measure HIGH on boot/reset/power cycle (no pulse LOW).
- [ ] Display/touch responsive; SETUP screen usable; deadman release stops motion request.
- [ ] Web AP `CYD-ROTOR-SETUP` reachable; config saves; password not logged.
- [ ] WS MOVE/STOP/HEARTBEAT work; disconnect/timeout forces STOP.

### ADC/calibration
- [ ] Sweep rotor feedback through divider; record raw/mV/azimuth.
- [ ] Capture north/end, save calibration, reboot, confirm persistence.
- [ ] Verify limits/wrap/invert behavior in UI/web; invalid/out-of-range gives fault, no relay enable.

### Only after pass
- [ ] Controlled indicator-only relay test with explicit validation procedure.
- [ ] Only then consider enabling `hardwareValidated` by dedicated workflow (never by normal web config).

## Hardware validation checklist (physical board required)

### Pre-power checks
- [ ] Confirm board is ESP32-2432S028R/resistive touch variant.
- [ ] Do **not** connect rotor motor/power load.
- [ ] Confirm relay module is active LOW; input HIGH keeps relay OFF.
- [ ] Confirm ADC signal conditioning limits GPIO35 to <= 3.3V at all rotor positions.
- [ ] Verify common ground/isolation strategy before connecting external circuitry.

### Display
- [ ] Firmware boots and display initializes.
- [ ] Diagnostics screen visible, no garbled colors/rotation.
- [ ] Backlight PWM works.

### Touch
- [ ] Touch idle reports no touch.
- [ ] Touch coordinates move consistently across screen corners/center.
- [ ] Calibration needed? record raw/mapped values.

### ADC (GPIO35 candidate)
- [ ] With no signal connected, record floating/noise behavior.
- [ ] With grounded input (through proper conditioning), reads ~0.
- [ ] With 3.3V reference/divider test point, reads near max expected value.
- [ ] Sweep rotor potentiometer slowly: raw/mV/filter change smoothly.
- [ ] Confirm no value exceeds safe range and warning triggers near 3.3V.

### Relay GPIO safety (NO MOTOR)
- [ ] Before upload/reset, relays default OFF with module wiring as planned.
- [ ] During boot, CW/CCW remain OFF (measure GPIO22/GPIO27 HIGH).
- [ ] During diagnostics loop, CW/CCW remain OFF.
- [ ] Interlock status reports OK.
- [ ] Only after this passes, consider controlled indicator-LED/load-bank test.

## Acceptance criteria for next phase

Proceed to rotor control logic only when all items pass:
- Display + touch stable for 5+ minutes.
- ADC stable and calibrated with known physical reference.
- GPIO22/27 never pulse LOW during boot/reset/diagnostics.
- External relay module behavior confirmed active LOW and safe on HIGH.
- Electrical isolation/conditioning reviewed.