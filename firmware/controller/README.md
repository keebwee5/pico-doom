# Pico B · Mando para DOOM

Compilar con Pico SDK 2.3.1 y `PICO_SDK_PATH` configurado. Si picotool ya está compilado, se puede indicar su directorio con `-Dpicotool_DIR=/ruta/a/picotool`.

```sh
cmake -S firmware/controller -B build-controller -DPICO_BOARD=pico2_w -DCMAKE_BUILD_TYPE=MinSizeRel
cmake --build build-controller --parallel 8
```

Cargar `build-controller/doom_controller.uf2` en B y el UF2 de juego con soporte de mando en A. Usar el [cableado de hardware](../../docs/02_HARDWARE.md). Centrar el potenciómetro antes de encender B. MENU abre el menú, W/S y A/D lo navegan, FIRE selecciona y USE acepta avisos de sí/no. En partida W/S avanzan y retroceden, A/D desplazan lateralmente, FIRE dispara, USE interactúa y WEAPON avanza al siguiente arma. El potenciómetro gira mientras esté fuera de la zona muerta.
