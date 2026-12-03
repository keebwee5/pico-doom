# Arquitectura de tres microcontroladores

```mermaid
flowchart LR
  B["Pico B: Controller<br/>8 botones + ADC"] -->|"UART del mando; por validar"| A["Pico A: Game<br/>DOOM + adaptador ST7735"]
  A -->|"SPI 3.3 V"| D["ST7735 160×128 paisaje"]
  A -->|"UART: telemetría"| C["Pico C: Server<br/>score + Wi-Fi HTTP"]
  C -->|"HTTP Wi-Fi local"| E["Celular / laptop<br/>dashboard"]
```

## Módulos sugeridos
- `display`: ST7735 init, ventanas, paleta→RGB565, flush, orientación, benchmarks.
- `doom_adapter`: extracción de framebuffer/estado del motor; aislamiento de upstream.
- `input`: estado de botones, ADC, debouncing, transformación a acciones DOOM.
- `telemetry`: serializador no bloqueante en GAME; parser robusto en SERVER.
- `score`: fórmula determinista, por partida/nivel y validación de datos.
- `dashboard`: HTTP local con estado en memoria, actualización sin bloquear serial.

## Decisiones ABI/API pendientes
1. Interfaz del framebuffer: puntero y formato, buffer parcial o completo, escala, callbacks.
2. Controller→Game: UART para el prototipo. [ADR-0003](adr/0003-uart-controller.md).
3. Game→Server: UART0, A GP0 → C GP1. [ADR-0004](adr/0004-uart-telemetry.md).
4. Dashboard: SERVER se une a una red existente con DHCP. Las credenciales se configuran localmente. [ADR-0005](adr/0005-server-wifi-station.md).

## Regla de resiliencia
Fallo de red/servidor no debe congelar el juego; pérdida de mando produce estado neutro seguro. Registrar tiempos de espera.

## Estado de integración

GAME presenta una imagen RGB565 de 128×128 centrada en la TFT de 160×128. CONTROLLER envía ocho botones y un eje ADC por UART cableado. El operador reportó imagen y respuesta del mando. SERVER incorpora receptor UART, score de nivel y dashboard local. Los builds y las pruebas locales figuran en [resultados](tests/RESULTS.md). Queda por probar el montaje completo con las tres placas.
