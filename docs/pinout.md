# Pinout - CYD HAM Rotor Controller

## Target board

- **Assumed:** ESP32-2432S028R (CYD 2.8", ILI9341, XPT2046 resistive touch, ESP32-WROOM-32)
- **Must validate on physical board revision** before wiring external hardware.

## Confirmed CYD baseline pins (reference)

| Function | GPIO | Notes | Source |
|---|---:|---|---|
| TFT MOSI | 13 | HSPI | Random Nerd Tutorials / espboards.dev / witnessmenow |
| TFT MISO | 12 | HSPI, strapping | same |
| TFT SCLK | 14 | HSPI | same |
| TFT CS | 15 | active low, strapping | same |
| TFT DC | 2 | strapping | same |
| TFT BL | 21 | backlight, active HIGH | same |
| Touch CS | 33 | XPT2046 | same |
| Touch IRQ | 36 | input-only | same |
| Touch MOSI | 32 | separate from TFT SPI on common CYD wiring | same |
| Touch MISO | 39 | input-only | same |
| Touch CLK | 25 | | same |
| LDR | 34 | ADC1_CH6, input-only, onboard LDR | same |
| RGB R/G/B | 4/16/17 | active low | same |
| Speaker | 26 | DAC | same |
| SD CS/SCK/MISO/MOSI | 5/18/19/23 | VSPI | same |
| P3 header | GND,35,22,21 | GPIO21 is backlight | same |
| CN1 header | GND,22,27,3.3V | GPIO22 shared with P3 | same |

## Project pin candidates (first delivery)

| Function | GPIO | Type | Safe boot | Validation status | Notes |
|---|---:|---|---|---|---|
| Rotor relay CW | 22 | Output | Set `HIGH` (OFF) before `pinMode(OUTPUT)` | **Candidate, pending physical validation** | Active LOW module. Do not energize motor in this phase. |
| Rotor relay CCW | 27 | Output | Set `HIGH` (OFF) before `pinMode(OUTPUT)` | **Candidate, pending physical validation** | Active LOW module. Never active with CW. |
| Rotor position ADC | 35 | Input-only ADC1_CH7 | N/A | **Candidate, pending physical validation** | Preferred over GPIO34 because GPIO34 is tied to onboard LDR in common CYD. |

## Why GPIO35 instead of GPIO34

The prompt reference mentions GPIO34. On standard CYD boards, GPIO34 is connected to the onboard LDR. This can bias/contaminate rotor potentiometer readings unless the LDR is physically isolated.

**Decision for first delivery:** use GPIO35 (P3, ADC1_CH7, input-only) as initial ADC candidate. If GPIO34 is required, document LDR isolation and validate with multimeter before connecting rotor sensor.

## Electrical constraints

- ESP32 ADC input: **max 3.3V**. Never feed rotor voltage directly.
- Relay module: **active LOW**. OFF level is HIGH.
- Boot safety: CW/CCW outputs forced HIGH at startup and continuously enforced in diagnostics mode.
- No motor/power load during first delivery.
- Common GND only if the external architecture allows it; prefer isolation for rotor drive circuitry.

## Physical validation checklist

- [ ] Confirm board silkscreen/revision (2432S028R/Rv2/Rv3/other).
- [ ] Confirm GPIO22 continuity on P3/CN1 and no conflicting use.
- [ ] Confirm GPIO27 continuity on CN1 and no conflicting use.
- [ ] Confirm GPIO35 available and not tied to unexpected circuitry.
- [ ] Confirm relay module is active LOW and has safe idle with input HIGH.
- [ ] Confirm ADC signal conditioning keeps GPIO <= 3.3V in all rotor positions.
- [ ] Confirm relay outputs remain HIGH during ESP32 reset/boot.