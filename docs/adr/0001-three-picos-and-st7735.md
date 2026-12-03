# ADR-0001: Tres Pico 2 W y display ST7735

**Fecha:** 2026-11-19
**Estado:** Proposed (hardware elegido por usuario; compatibilidad por validar)

## Contexto
La prepropuesta del proyecto contempla consola DOOM, un control separado y un servidor de telemetría. El usuario compró una TFT ST7735 SPI de ~1.8", 128×160, en lugar de la solución HDMI inicialmente contemplada.

## Decisión de arquitectura
Pico A ejecutará el juego y controlará ST7735; Pico B leerá 8 pulsadores y un potenciómetro; Pico C recibirá telemetría por UART y ofrecerá dashboard Wi-Fi. El enlace Controller→Game requiere decisión posterior USB HID vs UART.

## Consecuencias
A favor: módulos separables, demostración de SPI/ADC/UART/Wi-Fi. En contra: complejidad de sincronización/cableado, RAM limitada, cambio de salida de video a implementar, evaluación académica por verificar.

## Validación pendiente
F0 comparar ports; F1 medir pantalla; F2 ejecutar motor; F3 cerrar transporte de mando y F4 verificar dashboard.
