# CYD HAM Rotor Controller

Projeto independente para controle de rotor de antena direcional (HAM Radio) usando **ESP32 CYD 2.8" (ESP32-2432S028, variante resistiva/XPT2046 a validar fisicamente)**.

**Identidade do projeto:** PU5ASM · Artur MS

> **Segurança:** `ROTOR_POWER_CONTROL_ENABLED=0` por padrão. **Não energiza relés/motor** até validação física completa. `MOTION_REQUESTED` nunca deve implicar `RELAY_OUTPUT_ENABLED` sem gates satisfeitos.

## Status

- **Compila:** `pio run -e cyd` PASS.
- **Potência do rotor:** DESABILITADA por design/compile gate.
- **Validação física:** PENDENTE (obrigatória antes de qualquer carga).
- **GPIO35:** candidato ADC; validar na placa (conflito GPIO34/LDR em CYD padrão).

## O que está implementado

- **Base PlatformIO**: `espressif32@6.9.0`, Arduino, `env:cyd`, `env:cyd_release`, `env:native`.
- **Display/Touch**: LovyanGFX + XPT2046; calibração touch persistida em NVS.
- **UI local**: telas MAIN/INFO/SETUP, rosa dos ventos, azimute 000°, deadman CW/CCW (intenção apenas), calibração/limites na tela.
- **ADC/Calibração**: GPIO35 candidato, filtro, detecção de falhas, calibração north/end/offset/limites/wrap/inversão, persistência NVS.
- **Máquina de segurança**: estados separados `POSITION_VALID`, `MOTION_REQUESTED`, `RELAY_OUTPUT_ENABLED`; interlock CW/CCW, atraso de reversão, timeout, gates `hardwareValidated && powerControlEnabled`.
- **Rede/Web**: AP `CYD-ROTOR-SETUP` + STA fallback/retry, HTTP + WebSocket `/ws`, estado compartilhado, STOP em disconnect/timeout/erro.
- **APIs**: `/api/status`, `/api/config` GET/POST, `/api/calibration/*`, `/api/touch/calibrate`, `/api/reboot`, `/api/hardware/validate` (explícito, não habilita potência).
- **Persistência**: NVS schema versionado; migração; senha Wi-Fi nunca logada/exposta.

## Segurança e gates

- Relés **ativos em LOW**; boot seguro força HIGH/OFF.
- `ROTOR_POWER_CONTROL_ENABLED=0` (compile). Mesmo com `hardwareValidated=true`, saída física permanece bloqueada enquanto compile gate estiver off.
- `hardwareValidated` default `false`; só pode ser setado por workflow explícito `/api/hardware/validate` com confirmação, após bancada sem carga.
- Comandos web/touch representam **intenção**; firmware decide saída.

## Pinagem candidata (validar fisicamente)

| Função | GPIO | Nota |
|---|---:|---|
| Relé CW | 22 | Saída, ativo LOW, OFF=HIGH |
| Relé CCW | 27 | Saída, ativo LOW, OFF=HIGH |
| ADC rotor | 35 | Input-only ADC1_CH7, **<=3.3V** |
| ADC alternativo | 34 | Só se LDR onboard isolado; GPIO34 conflita com LDR na CYD padrão |

Veja `docs/pinout.md` e `docs/wiring.md`.

## Build

```powershell
C:\Users\Artur\.platformio\penv\Scripts\pio.exe run -d C:\Users\Artur\cyd-ham-rotor-controller -e cyd
```

Upload/monitor:

```powershell
C:\Users\Artur\.platformio\penv\Scripts\pio.exe run -d C:\Users\Artur\cyd-ham-rotor-controller -t upload
C:\Users\Artur\.platformio\penv\Scripts\pio.exe device monitor -b 115200
```

## Validação antes de qualquer potência

Siga `docs/testing.md` (Bench validation checklist - NO MOTOR / NO POWER LOAD). Não conectar motor/carga indutiva antes de:

1. GPIO22/27 HIGH em boot/reset/power cycle.
2. ADC condicionado <=3.3V em todo curso.
3. Calibração persistente e falhas tratadas com STOP/saída OFF.
4. WS disconnect/timeout/deadman resultam em STOP.
5. Revisão elétrica de isolamento/driver de relé.

## Estrutura

```text
cyd-ham-rotor-controller/
  platformio.ini
  include/               # headers HAL/app
  src/                   # main, network, web, ui, controller
  lib/rotor_logic/       # calibração e máquina de segurança (testável)
  data/
  docs/                  # pinout, wiring, libraries, testing, acceptance, troubleshooting
  test/
```

## Documentação

- `docs/pinout.md` - pinagem candidata e conflitos CYD.
- `docs/wiring.md` - diagrama/condicionamento (DRAFT, validar fisicamente).
- `docs/libraries.md` - dependências, versões e fontes.
- `docs/testing.md` - log de builds e checklist de bancada.
- `docs/acceptance.md` - critérios de aceite.
- `docs/troubleshooting.md` - diagnóstico e recuperação segura.
