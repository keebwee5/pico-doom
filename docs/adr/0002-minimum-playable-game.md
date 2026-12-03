# ADR-0002 — Primera versión jugable

**Fecha** 2026-11-19. **Estado** adoptado para implementación, validación física pendiente.

Actualiza la prioridad y el enlace de mando de [ADR-0001](0001-three-picos-and-st7735.md). GAME y CONTROLLER son Pico 2 W. El enlace del mando será UART cableado. La tercera placa, Wi-Fi, telemetría, dashboard y score quedan pospuestos. El mando prevé W/A/S/D, FIRE, USE, RUN, MENU y un eje ADC.

Para la TFT se elige [ThumbyDOOM 22070a1](https://github.com/austinio7116/ThumbyDOOM/tree/22070a1ef3e24cd3255fcaa29ef95c0f763516fa). Es un proyecto distinto del Thumby evaluado en F0. Tiene código para render nativo indexado de 128×128, composición a RGB565 y salida SPI GC9107. Cambiar el transporte conserva el sincronismo, paleta, HUD y menús. PicoPlus parte de HSTX, RGB555, 320×200 y overclock; llevarlo a SPI implica sustituir más piezas. El submódulo PicoPlus permanece como referencia y alternativa.

Conservar upstream mediante SHA fijado y un parche aplicado a copia de build. Mantener el render nativo 128×128 centrado con 16 columnas negras a cada lado, reutilizando el RGB565 existente. Mantener reloj nominal. Audio, persistencia y entrada se difieren en este primer build. Validar patrón físico antes de validar juego. El motor vendorizado declara GPL v2; revisar también avisos, permisos del código de plataforma y datos antes de redistribuir.
