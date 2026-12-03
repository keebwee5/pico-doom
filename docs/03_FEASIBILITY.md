# F0 — Factibilidad de DOOM shareware en Pico 2 W

**Veredicto 2026-11-19: `CONDITIONAL`.** PicoPlus es la base recomendada para un experimento de adaptación. El build original quedó `BLOCKED` en preflight y las pruebas físicas están `NOT-RUN-HW`. Base del proyecto `8da2f26`, rama `spike/F0.1-feasibility`. Véanse [procedencia](REFERENCES.md) y [evidencia](tests/RESULTS.md).

## Comparación de estrategias

| Criterio | A. PicoPlus | B. Thumby Color |
| --- | --- | --- |
| Fuente modificable | Motor, backend HSTX y conversor en el árbol fijado a `6fbb762c` | Árbol `77982bc3`: GPL v2, README, docs, script y binarios. La guía menciona `src/` y CMake, ausentes en ese SHA |
| Hardware | Baseline Pico 2 + breakout DVI, USB host nativo, I2S opcional. La TFT y Pico 2 W requieren otra configuración | Autor reporta RP2350, pantalla 128×128 y 270 MHz. El backend y su compatibilidad ST7735 quedan sin verificar |
| Memoria y datos | WHX en flash, mapa inspeccionable. Pico 2 W tiene 520 KiB SRAM y 4 MiB flash | WHX a `0x10100000`, heap SDK cero según guía. Sin ELF/map reproducible desde lo publicado |
| Entrada y estado | HID, eventos y estructuras del juego accesibles | Botones y SFX descritos. Implementación y puntos de extracción sin verificar |
| Reutilización | GPL v2 en COPYING, cabeceras con cláusulas propias y avisos de dependencias por conservar | Referencia de viabilidad reportada. Buscar fuente completa y auditar procedencia antes de elegirla |

PicoPlus deriva de RP2040 DOOM de Graham Sanderson, cuya rama `rp2` deriva de Chocolate Doom. RP2040 DOOM documenta VGA y compresión para 2 MiB; PicoPlus añade HSTX, audio HDMI, perfiles RP2350 y USB HID. El antecedente y Thumby se fijan en [Referencias](REFERENCES.md). La variante completa de PicoPlus usa SD y PSRAM. La candidata es `doom_tiny` shareware, con `WHD_SUPER_TINY=1`.

## Flujo inspeccionado en PicoPlus

Rutas relativas a `third_party/pico-doom/`.

- `src/doom/d_main.c:D_Display` compone la escena y llama a `src/pd_render.cpp:pd_end_frame`, que publica el cuadro y overlays mediante `render_frame_ready`. `I_FinishUpdate` del backend Pico está vacío. `src/pico/i_video.c:new_frame_stuff` toma el cuadro y libera `display_frame_freed`. Si desaparece el consumidor sin reemplazar ese intercambio, `pd_end_frame` queda esperando.
- `src/i_video.h` fija 320×200 con 168 filas en la vista principal. En `src/pico/i_video.c`, `frame_buffer[2]` almacena índices de 8 bits. `I_SetPaletteNum`, `new_frame_init_overlays_palette_and_wipe`, `scanline_func_*` y `composite_overlay_scanline` intervienen en paleta, transiciones, HUD y menús. Leer únicamente el buffer indexado perdería partes de la imagen. El perfil DVI convierte a RGB555. Validar colores y orden de bytes al pasar a RGB565.
- `I_InitGraphics` reserva `doom_rgb_fb` y registra callbacks vía `doom_hdmi_init`. `doom_hstx_vsync_cb` marca trabajo; `doom_hstx_bg_task` compone el cuadro fuera de IRQ en el segundo núcleo. `doom_hstx_scanline_cb` duplica horizontalmente y mapea filas a 480 líneas. El driver en `3rdparty/pico_shared_drivers/drivers/pico_hdmi/video_output.{c,h}` alimenta HSTX por DMA para el modo 640×480 con reloj de píxel 25.2 MHz. Su cadencia de señal (~60 Hz) es independiente de los cuadros producidos por el motor.
- `src/i_main.c` fija `DOOM_CPU_KHZ=384000`, eleva el regulador a 1.50 V y ajusta QMI y PLL para HSTX/USB. El baseline es de compilación. Para GAME a frecuencia nominal hay que aislar esa inicialización y medir rendimiento. El HSTX del perfil DVI usa GP18, previsto para SCK de la TFT, y la configuración LED GP25 de Pico 2 no se traslada directamente a Pico 2 W.
- `src/pico/i_picosound.c:I_Pico_UpdateSound` mezcla audio y alimenta `hstx_push_audio_sample` / `audio_i2s_enqueue_sample`. La primera prueba de juego debe desacoplar el audio y verificar que el mixer y las esperas de fade no bloqueen el loop. `src/pico/i_input.c:I_GetEvent` ejecuta `tuh_task` y consulta `pico_usb_hid_poll` de `src/pico/i_usbhid.cpp`. Los eventos entran por `D_PostEvent`. Para F3, contrastar el USB host disponible con UART, alimentación y desconexión mediante ADR; para giro continuo revisar semántica de joystick/mouse existente.
- Telemetría F4: tomar snapshot de `players[consoleplayer]` tras avanzar el tic en el núcleo del juego. `src/doom/d_player.h:player_t` ofrece `health`, `armorpoints`, `readyweapon`, `ammo[]`, `killcount`, `itemcount`, `secretcount`. `src/doom/doomstat.h` expone `gamemap`, `gamestate`, `leveltime` y episodio. `TICRATE=35` en `src/i_timer.h`. Definir ammo sin tipo, reinicios por nivel y transición a intermisión antes de calcular score. Enviar por cola acotada y UART sin bloqueo.

## Presupuesto y mapa

| Partida | Bytes | Evidencia |
| --- | ---: | --- |
| Dos buffers indexados 320×168 | 107 520 | Declaración en fuente |
| Intermedio RGB555 320×200 | 128 000 | Reserva dinámica del baseline HSTX |
| Paleta de salida 256×16 bits | 512 | Declaración en fuente |
| Anillo audio HSTX | ~36 KiB | Reserva fija desde `0x20076000` en perfil DVI, por confirmar en mapa |
| Frame RGB565 160×128 / 160×100 | 40 960 / 32 000 | Propuesta, un buffer |
| Dos bloques de ocho filas RGB565 | 5 120 | Propuesta para solapar conversión y DMA |

La zona de DOOM en `src/pico/i_system.c:I_ZoneBase` parte de `__end__` alineado y termina en `SHORTPTR_BASE+0x40000=0x20076000`. Los punteros comprimidos en `src/doomtype.h` requieren que el inicio quede por encima de `0x20036000`. La ventana de 256 KiB es un límite de direccionamiento, no memoria libre. `PICO_HEAP_SIZE=0` y `PICO_CORE1_STACK_SIZE=0x4f8` aparecen en CMake; revisar flags efectivos, secciones scratch y pila de ambos núcleos. Los buffers dinámicos y reservas fijas requieren contabilidad aparte del total del ELF. Tras compilar, extraer `__end__`, símbolos de pila y tramos de carga con `arm-none-eabi-nm -n`, `arm-none-eabi-size -A`, `arm-none-eabi-objdump -h` y el mapa. En F2 medir mínimo libre de zona y máximo uso de pilas durante niveles, menús y wipes.

`doom1.whx` mide **1 800 344 bytes** localmente. `src/w_file_memory.c` lee y valida `IWHX` en `TINY_WAD_ADDR` via XIP. `src/whd_gen/` genera el formato comprimido a partir del WAD. El perfil DVI standalone coloca código desde `0x10000000` y WHX en `0x10080000`, hasta `0x10237898` exclusivo. Verificar que cada sección de carga del firmware termine antes de `0x10080000` y que reservas adicionales quepan antes de `0x10400000`. Las variantes bootloader cambian la base WHX a `0x10200000`. Los tamaños de UF2 incluyen overhead y no sirven como ocupación flash directa. La licencia del código no acredita redistribución del WHX ni de UF2 que incluyan datos.

## Build original y condiciones para avanzar

`bash scripts/doctor.sh` encontró Git 2.56.0, CMake 4.4.4, GNU Make 4.4.1, ARM GCC 16.2.0, GCC host 16.2.1 y Python 3.14.8. Ninja y picotool no están en PATH. El README de PicoPlus documenta GCC 13.2.Rel1 en CI. No se encontró SDK/extras en las rutas inspeccionadas. SDK 2.3.1 es una versión candidata por el historial del commit fijado. Fijar TinyUSB del SDK y SHA de pico-extras antes de reclamar reproducción. El perfil DVI usa USB nativo y no requiere Pico-PIO-USB externo.

Reejecutar tras disponer de SDK y extras, con una copia de trabajo separada para no generar archivos en el submódulo. El script ya inspeccionado, invocado sin parámetros, configura `MinSizeRel`, `PICO_BOARD=pico2`, `USE_HSTX=1`, `ENABLE_PIO_USB=0`, compila y convierte el WHX a UF2. Proveer picotool compatible o documentar cómo se obtiene. Corroborar ambos UF2 porque el script termina con `exit 0` tras la conversión.

```bash
bash scripts/doctor.sh
f0_build=$(mktemp -d /tmp/pico-f0-build.XXXXXX)
cp -a third_party/pico-doom/. "$f0_build/"
PICO_SDK_PATH=/ruta/absoluta/pico-sdk PICO_EXTRAS_PATH=/ruta/absoluta/pico-extras \
  bash "$f0_build/adafruitdvisd-build.sh" >"$f0_build/build.log" 2>&1
# Comprobar el código de salida de la línea anterior y revisar build.log.
find "$f0_build/build_adafruitdvisd" -type f \( -name '*.elf' -o -name '*.map' -o -name '*.uf2' \)
arm-none-eabi-size -A "$f0_build/build_adafruitdvisd/src/doom_tiny.elf"
arm-none-eabi-objdump -h "$f0_build/build_adafruitdvisd/src/doom_tiny.elf"
arm-none-eabi-nm -n "$f0_build/build_adafruitdvisd/src/doom_tiny.elf"
```

## Adaptación recomendada y primer experimento

**A. Mantener el render de 320×200 y reemplazar el consumidor de cuadros.** Tras un ADR y autorización para adaptar upstream, probar que se mantienen semáforos, overlays y paleta. Componer filas fuera de IRQ, reducir 2:1 a 160×100 y convertir a RGB565 por bloques. Poner 14 filas negras arriba y abajo. Retirar el intermedio HSTX de 125 KiB solo tras validar el reemplazo. Comparar con 160×120 (corrige a 4:3, cuatro filas de margen por lado vertical) y 160×128 (llena área con deformación vertical). Revisar legibilidad de textos/HUD, tearing y transiciones. Para F2, validar build Pico 2 W y medir tiempo de render, composición, SPI y margen de memoria por separado.

**B. Reutilizar backend para pantalla pequeña cuando aparezca su fuente.** Verificar primero un SHA con código, driver/pines, licencias, build y RAM; trasladar el transporte a ST7735 y repetir mediciones a reloj nominal. Hoy Thumby solo aporta una referencia publicada. Si A queda corta de RAM o SPI, probar composición por bloques y presentar a menor cadencia consumiendo el handshake normalmente. Si sigue sin margen, buscar una base con backend pequeño compilable y elevar la decisión antes de alterar requisitos.

**F1, primer archivo propuesto `firmware/game/CMakeLists.txt`.** Definir un target de patrón standalone `PICO_BOARD=pico2_w`, con HAL `display/st7735.{c,h}` para init, orientación, offsets, RGB/BGR, ventanas y escritura, y una app separada para colores, rejilla de bordes y rectángulo móvil. Usar pinout provisional de hardware, confirmar variante y BL/VCC con operador antes de alimentar. Probar SPI conservador y subir por pasos registrando frecuencia efectiva. Comparar transferencia bloqueante y DMA solo después de verificar el patrón. Medir desde envío de ventana hasta fin efectivo del último bit, además de fill y tiempo total por cuadro, con temporizador y GPIO de marca si hay analizador. Reportar mínimo, mediana y máximo, errores, placa, firmware y foto/video. A 8/16 MHz el payload de pantalla completa tarda 40.96/20.48 ms, y el de 160×100 tarda 32/16 ms. A 16 MHz equivalen a máximos teóricos de 48.8/62.5 transferencias por segundo, sin comandos, composición, esperas ni render. T-101 y T-102 necesitan evidencia física antes de avanzar a la integración F2. El cambio académico HDMI→TFT sigue pendiente de confirmación.
