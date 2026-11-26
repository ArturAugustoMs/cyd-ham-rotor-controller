# Acceptance Criteria - CYD HAM Rotor Controller

## Build & safety gates

- [x] `pio run -e cyd` compila sem erros.
- [x] `ROTOR_POWER_CONTROL_ENABLED=0` por padrão.
- [x] `hardwareValidated=false` por padrão.
- [x] Boot seguro: GPIO22/27 configurados como saída HIGH (OFF) antes da lógica de controle.
- [x] `enforceRelayOutputs()` mantém relés OFF quando gate não satisfeito.

## State separation

- [x] `POSITION_VALID` separado de `MOTION_REQUESTED` e `RELAY_OUTPUT_ENABLED`.
- [x] UI/web exibem os três estados.
- [x] Pedido de movimento não energiza relé quando `hardwareValidated`/`powerControlEnabled` bloqueados.

## Safety behavior

- [x] Nunca CW e CCW simultâneos.
- [x] Atraso de reversão configurável.
- [x] Timeout de movimento força STOP.
- [x] STOP em WebSocket disconnect.
- [x] Deadman touch: release/saiu do botão => STOP.
- [x] API/WS rejeitam payload inválido/tamanho/rate básico.

## Calibration & persistence

- [x] NVS schema versionado com migração.
- [x] Calibração ADC north/end/offset/limits/wrap/invert persistida.
- [x] Calibração touch persistida.
- [x] Senha Wi-Fi não logada nem exposta por GET config.

## Network/UI

- [x] AP `CYD-ROTOR-SETUP` disponível para setup.
- [x] STA conecta quando configurado; fallback/retry.
- [x] Web UI responsiva com estado WebSocket.
- [x] Endpoints HTTP para status/config/calibração/reboot/touch-cal.

## Physical validation (PENDING - required)

- [ ] Confirmar revisão exata CYD 2432S028R.
- [ ] Validar GPIO35 ADC (ou GPIO34 com LDR isolado) em bancada.
- [ ] Confirmar GPIO22/27 HIGH em boot/reset/power cycle.
- [ ] Confirmar ADC <= 3.3V em todo curso.
- [ ] Validar módulo relé active LOW e isolamento/driver.
- [ ] Executar testes sem carga com evidências.
- [ ] Somente após aprovação: workflow controlado para `hardwareValidated`; manter `ROTOR_POWER_CONTROL_ENABLED=0` até sign-off final.
