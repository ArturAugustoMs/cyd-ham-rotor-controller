# Wiring / Connection Diagram (DRAFT - requires physical validation)

> **STATUS: NOT VALIDATED ON PHYSICAL HARDWARE.** Do not connect motor power until every item is checked on the actual CYD board and relay module.

## Assumed board
- ESP32-2432S028R (CYD 2.8", ILI9341, XPT2046 resistive touch, ESP32-WROOM-32)

## Candidate connections

```text
                          +-----------------------------+
                          |        ESP32 CYD 2432S028   |
Rotor Potentiometer       |                             |
  GND  -------------------+ GND (common only if safe)   |
  Wiper --[divider/prot]--+ GPIO35 (ADC1_CH7, INPUT)    |  <= 3.3V ONLY
  Vref (3.3V) ------------+ 3.3V (if used, verify)      |
                          |                             |
Relay Module (active LOW)  |                             |
  IN1 (CW)  --------------- GPIO22 (OUTPUT, safe HIGH) |
  IN2 (CCW) --------------- GPIO27 (OUTPUT, safe HIGH) |
  VCC  -------------------- 5V/3.3V per module spec    |  DO NOT power coil from GPIO
  GND  -------------------- GND                         |
                          +-----------------------------+

Relay contacts: connect to rotor controller CW/CCW inputs per rotor manual.
Use separate power supply/isolation as required by rotor hardware.
```

## Mandatory electrical rules
- GPIO35: **never exceed 3.3V**. Use divider/conditioning/isolation for rotor feedback voltage.
- GPIO22/27: logic outputs only; **never drive relay coils directly**. Use relay module with proper driver/optocoupler.
- Relays **active LOW**. Safe idle is HIGH.
- Confirm boot/reset states do not pulse relays LOW; add external pull-ups/driver safeguards if needed.
- No motor/power load during bring-up.

## Validation checklist
- [ ] Confirm CYD revision/silkscreen.
- [ ] Continuity test GPIO22, GPIO27, GPIO35 to intended header pads.
- [ ] Confirm GPIO35 not affected by onboard LDR, or isolate LDR if using GPIO34.
- [ ] Measure ADC at wiper across full rotor travel: always <= 3.3V.
- [ ] With ESP32 resetting/booting, measure GPIO22/27 remain HIGH or relay remains OFF.
- [ ] Test with indicators/meter only before connecting motor.