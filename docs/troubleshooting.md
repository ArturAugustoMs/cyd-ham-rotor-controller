# Troubleshooting - CYD HAM Rotor Controller

## Safety first

- If behavior is unexpected: remove motor/power load, keep `ROTOR_POWER_CONTROL_ENABLED=0`, reboot, inspect serial logs.
- Never bypass relay gates in firmware for "quick tests" on live hardware.

## No display / garbled display

- Confirm CYD variant is 2432S028R (ILI9341 + XPT2046).
- Check backlight pin and LovyanGFX pin map in `src/display_hal.cpp`.
- Rebuild with `pio run -e cyd` and monitor boot logs.

## Touch inaccurate

- Run touch calibration (`/api/touch/calibrate` or display flow).
- Confirm calibration persisted (`touchCalibrated=true` in config).
- Check for touch/display rotation mismatch.

## ADC invalid / noisy

- **GPIO35 is candidate only**. Confirm it is physically connected and not floating.
- CYD GPIO34 conflicts with onboard LDR; use GPIO35 unless LDR is isolated.
- Ensure rotor feedback is conditioned to **<= 3.3V**. Over-voltage triggers fault and invalid position.
- Use shielded wiring and common ground strategy appropriate for isolation.

## Relays click on boot/reset

- **Stop immediately**. Disconnect load.
- Verify GPIO22/27 wiring, pull-ups/pulldowns, and relay module active-level.
- Confirm firmware sets OUTPUT + HIGH before other init; measure with scope/meter.
- Do not enable power control until boot/reset is clean.

## Wi-Fi setup issues

- If no STA configured, device should provide AP `CYD-ROTOR-SETUP`.
- Connect to AP, open `http://192.168.4.1/` (or device AP IP), set SSID/callsign/antenna, save and reboot.
- Password is never logged; if unsure, re-enter and save.

## WebSocket commands not moving rotor

- Expected while safety gates are blocked. Check `MOTION_REQUESTED`, `RELAY_OUTPUT_ENABLED`, `hardwareValidated`, `powerControlEnabled`, and `fault`.
- Movement intent requires heartbeat and active session; disconnect/timeout forces STOP.
- Physical relay energization is only possible after validation workflow and compile gate enabled.

## Calibration not persisting

- Check NVS init/load logs (`config_store`).
- Use save endpoints/buttons; reboot and confirm `/api/config`.
- If schema migration fails, device falls back to defaults but keeps `hardwareValidated` conservative behavior where applicable.
