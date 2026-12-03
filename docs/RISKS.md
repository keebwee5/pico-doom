# Registro de riesgos

| ID | Riesgo | Impacto | Mitigación / prueba | Estado |
| --- | --- | --- | --- | --- |
| R1 | Port HDMI no se adapta fácilmente a ST7735 | Alto | F0 arquitectura + F1 pantalla + F2 integración incremental | Abierto |
| R2 | SPI reduce FPS a nivel no jugable | Alto | Benchmark real, escalado, DMA, flush parcial | Abierto |
| R3 | Memoria SRAM o flash insuficiente | Alto | .map, medidas reales, buffers parciales, build shareware | Abierto |
| R4 | Pantalla mal alimentada/offset equivocado | Medio/Alto | Inspección del módulo y test de patrón | Abierto |
| R5 | USB HID host muy complejo para Game | Medio/Alto | ADR y fallback UART | Abierto |
| R6 | UART + Wi-Fi del server se bloquean mutuamente | Medio | Colas, pruebas de estrés, no bloquear recepción | Abierto |
| R7 | Firmware/game assets no redistribuibles | Alto | Auditoría de licencias, ignorar WAD/WHX | Abierto |
| R8 | Cambiar HDMI por TFT incumple evaluación | Alto | Validar requisitos con profesor, registrar alcance | Abierto |
| R9 | Dificultad para explicar decisiones técnicas durante la demo | Alto | Documentación técnica, guion, preguntas de defensa y demo | Abierto |
| R10 | Dañar hardware por error eléctrico | Alto | Diagrama, tensión GPIO 3.3 V, BL/VCC verificadas | Abierto |

## Observaciones de F0

- R1: HSTX consume cuadros y libera el semáforo que espera el productor. F2 debe comprobar cuadros sucesivos, HUD, menús, paleta y wipes con el consumidor SPI.
- R2: el baseline de PicoPlus cambia reloj y voltaje. Medir el nuevo transporte a reloj nominal y distinguir rendimiento de render del límite de SPI.
- R3: confirmar el mapa y la zona del motor antes de presupuestar SRAM libre. Evitar otro framebuffer completo en el primer spike.
- R5: HID nativo disponible en upstream. Quedan por verificar alimentación, latencia y comportamiento ante desconexión en Pico 2 W.
- R7: el WHX local es reproducible como entrada al build por hash. Su redistribución y la de los UF2 con datos quedan pendientes de revisión.

## Observaciones de la primera misión

- R1: la ruta ThumbyDOOM cambia GC9107 por ST7735 y conserva la composición. Arranque, HUD y transiciones quedan por observar.
- R2: SPI síncrono con 32 768 bytes por cuadro del juego. A 8 MHz solicitados el payload ideal toma 32.77 ms. Usar la frecuencia efectiva y medir también tiempo de render y composición.
- R3: el enlace usa una pila principal de 4 KiB por el límite de SCRATCH_Y del linker SDK. El port original pide 8 KiB. Medir mínimo de pila en escenas exigentes antes de declarar estabilidad y reubicar/ampliar si hace falta. La holgura estática no mide el pico de la zona dinámica interna.
- R4: el perfil mínimo usa MADCTL 0x60, offsets 0/0 y RGB565. La configuración del módulo comprado se decide con patrón y etiquetado eléctrico.
- R7: el WHD se genera y empaqueta en almacenamiento local fuera del repo. La redistribución del WHD, UF2 de datos y fuentes de plataforma requiere revisión de sus términos.
