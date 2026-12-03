# Runbook — herramientas, compilación y prueba

## Diagnóstico del host

```bash
bash scripts/doctor.sh
```

El diagnóstico no instala paquetes ni altera configuración. Registra salida relevante en `docs/tests/RESULTS.md`.

## Inicializar el submódulo

```bash
git submodule update --init --recursive
cd third_party/pico-doom
git rev-parse --short HEAD
```

No modificar ni agregar archivos nuevos dentro del submódulo sin acordar estrategia de fork/patch. Los comandos de compilación concretos deben tomarse del README de la revisión descargada, no adivinar scripts.

## Build embebido

Conservar los `CMakeLists.txt` como fuente. Configurar las compilaciones con `cmake -S <fuente> -B build-<objetivo>` o usar un directorio de salida fuera del repositorio.

La F0 debe determinar dependencias host, CMake, toolchain, SDK exacto y opción `PICO_BOARD=pico2_w`. **Que el upstream compile con una placa HDMI distinta NO significa que soporte nuestra ST7735.**

No instalar paquetes automáticamente ni ejecutar scripts desconocidos sin inspeccionarlos.

## Evidencias de cada prueba

Registrar:

```text
ID, fecha, commit, fase, placa/conexión,
comando exacto, exit code/log,
resultado esperado, observado,
PROPOSED/CODED/BUILD-PASS/HOST-TEST-PASS/PASS-HW/BLOCKED,
foto/video/archivo local si existe,
problemas y siguiente experimento.
```

Para pruebas con GPIO, adjuntar fotografía de conexiones si la seguridad y la privacidad lo permiten. Para medición de FPS, indicar inicio/fin, número de fotogramas y condiciones.

## Primera misión · Pico 2 W y ST7735

### Dependencias y compilación del patrón

Se verificó Pico SDK 2.3.1 (`079c6f3`) con TinyUSB del SDK (`86ad6e5`), ARM GCC 16.2.0, CMake 4.4.4, Make y picotool (`2041936`). Si faltan checkouts, estos comandos los preparan bajo un directorio de trabajo local. El SDK puede descargar y compilar picotool si falta.

```bash
mkdir -p /tmp/pico-game-deps
git clone --depth 1 --branch 2.3.1 https://github.com/raspberrypi/pico-sdk /tmp/pico-game-deps/pico-sdk
git -C /tmp/pico-game-deps/pico-sdk submodule update --init --depth 1 lib/tinyusb
export PICO_SDK_PATH=/tmp/pico-game-deps/pico-sdk
export PICOTOOL_FETCH_FROM_GIT_PATH=/tmp/pico-game-deps/picotool
cmake -S firmware/game -B /tmp/pico-display-uf2 -DPICO_BOARD=pico2_w \
  -DCMAKE_BUILD_TYPE=MinSizeRel -DPICOTOOL_FETCH_FROM_GIT_PATH="$PICOTOOL_FETCH_FROM_GIT_PATH"
cmake --build /tmp/pico-display-uf2 --parallel 8
```

### Prueba física del patrón

1. Con la placa apagada, identificar la serigrafía del módulo y verificar si VCC admite 3.3 V y qué requiere BL. Si la identificación es ambigua, enviar fotos de ambas caras antes de conectar VCC o BL. Conectar GND común y las cinco señales de la [tabla GPIO](02_HARDWARE.md).
2. Mantener BOOTSEL al conectar la Pico GAME por USB. Copiar **solo** `/tmp/pico-display-uf2/display_probe.uf2` al volumen que aparezca. Esperar el reinicio.
3. Buscar líneas blancas en los cuatro bordes, barras rojo/verde/azul/blanco, marcador amarillo en la esquina superior izquierda, gradiente y rectángulo móvil. Si rojo y azul se intercambian, recompilar con `-DTFT_MADCTL=0x68`. Si falta algún borde, confirmar la orientación y ajustar `-DTFT_X_OFFSET` y `-DTFT_Y_OFFSET` según el módulo. `-DTFT_SPI_HZ` fija el baud solicitado, inicialmente 8 MHz.
4. En Linux abrir el puerto CDC que aparezca tras enchufar, por ejemplo `stty -F /dev/ttyACM0 115200 raw -echo` y `cat /dev/ttyACM0`. Guardar tres líneas `spi_hz=...`, foto de borde y colores, video del movimiento, perfil usado y placa. El reporte cada 32 cuadros separa tiempos de transferencia (incluye ventana y espera de fin de SPI) y tiempo medio de cuadro (también incluye generación del patrón).

### Firmware de juego y datos separados

```bash
git clone --no-checkout https://github.com/austinio7116/ThumbyDOOM /tmp/pico-game-deps/thumby
git -C /tmp/pico-game-deps/thumby checkout --detach 22070a1ef3e24cd3255fcaa29ef95c0f763516fa
game_work=$(mktemp -d /tmp/pico-doom-game.XXXXXX)
# Exportar el mismo perfil TFT confirmado en el patrón, si difiere del default.
bash scripts/build-doom-st7735.sh /tmp/pico-game-deps/thumby "$game_work/game"
cmake -S firmware/game/doom/whd_tool -B "$game_work/converter" \
  -DDOOM_VENDOR="$game_work/game/source/vendor/rp2040-doom" -DCMAKE_BUILD_TYPE=Release
cmake --build "$game_work/converter" --parallel 8
"$game_work/converter/whd_gen/whd_gen" /ruta/DOOM1.WAD "$game_work/doom1.whd" -no-super-tiny
# La partición de datos mide 3 MiB. Verificar antes de empaquetar.
test "$(stat -c %s "$game_work/doom1.whd")" -le 3145728
"$PICOTOOL_FETCH_FROM_GIT_PATH/picotool-build/picotool" uf2 convert \
  "$game_work/doom1.whd" -t bin "$game_work/doom1-data.uf2" -o 0x10100000 --family data --platform rp2350
```

Usar DOOM1.WAD shareware obtenido legalmente y conservar WAD/WHD/UF2 fuera de Git. Para un picotool instalado, sustituir el ejecutable bajo `PICOTOOL_FETCH_FROM_GIT_PATH` por el binario en PATH.

Una vez aprobado el patrón, entrar en BOOTSEL y copiar `doom1-data.uf2`. Tras el reinicio, entrar de nuevo en BOOTSEL y copiar `$game_work/game/build/thumbydoom.uf2`. El motor debería mostrar la pantalla de título y sus demos automáticas. Una zona central naranja indica datos ausentes/incompatibles o fallo de arranque del motor. Conservar foto/video del arranque y de al menos una transición al demo, SHA del firmware, hash del WHD y perfil TFT. El control y el sonido quedan fuera de esta prueba.

### Verificación local de artefactos

```bash
python3 tests/check_game_uf2.py /tmp/pico-display-uf2/display_probe.uf2 \
  "$game_work/game/build/thumbydoom.uf2" "$game_work/doom1-data.uf2" "$game_work/doom1.whd"
arm-none-eabi-size -A "$game_work/game/build/thumbydoom.elf"
arm-none-eabi-nm -n "$game_work/game/build/thumbydoom.elf" | grep -E 'Stack(Bottom|Top)|__end__|__flash_binary_end|doom1_whd_data'
```
