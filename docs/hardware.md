# Hardware - CYD HAM Rotor Controller

## Target

- ESP32-2432S028R (Cheap Yellow Display), 2.8" 320x240 ILI9341, XPT2046 resistive touch.
- Classic ESP32-WROOM-32 module.
- Two external relay channels (module active LOW).
- Analog rotor position feedback potentiometer (0-3.3V to ADC pin after conditioning).

## First-delivery hardware scope

This delivery validates only:

1. Display bring-up.
2. Touch bring-up.
3. ADC read on GPIO35 candidate.
4. Relay GPIO safe-state behavior **without motor load**.

It explicitly does **not** enable rotor power movement.

## Relay module

- Candidate pins: GPIO22 (CW), GPIO27 (CCW).
- Logic: **active LOW**.
- Safe state: **HIGH/OFF**.
- Boot behavior: set HIGH before pinMode OUTPUT; enforce HIGH in loop.
- Interlock requirement for future movement phase: CW and CCW never ON simultaneously; add reversal delay.

## ADC sensor

- Candidate pin: GPIO35 (ADC1_CH7, input-only).
- Rationale: ADC1 works with Wi-Fi; GPIO35 avoids onboard LDR conflict present on GPIO34 in common CYD boards.
- Input limits: 0-3.3V max at ESP32 pin. Use divider/protection for higher rotor voltages.
- Firmware config: 12-bit ADC, 11dB attenuation, 16-sample average, EMA filter.

## Display/touch

- LovyanGFX configured with separate SPI buses for TFT (HSPI) and touch (VSPI), matching CYD wiring.
- Backlight: GPIO21 active HIGH via PWM.

## Required physical validation before motor wiring

- Confirm exact CYD revision and connector pinout.
- Measure relay module idle/input behavior; ensure HIGH input keeps relay off.
- Confirm ESP32 boot/reset does not pulse relay inputs LOW. If it can, add external pull-ups/driver circuitry.
- Confirm rotor sensor signal never exceeds 3.3V at ADC pin.
- Test relay module with indicator LEDs or meter only, no motor load.