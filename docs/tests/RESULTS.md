# Registro de pruebas y evidencia

**Estado inicial:** no se han ejecutado pruebas del proyecto desde esta plantilla.

| ID | Fecha | Commit | Prueba | Esperado | Observado | Estado | Evidencia |
| --- | --- | --- | --- | --- | --- | --- | --- |
| T-000 | 2026-11-19 | — | Plantilla creada | Documentos iniciales | No es prueba física | PROPOSED | — |

## Matriz de pruebas esperadas (no ejecutadas)
- T-101: ST7735 colores + ventana completa, orientación/offset.
- T-102: throughput SPI y estimación/medición FPS con patrón.
- T-201: DOOM inicia, frames legibles, tiempos, memoria.
- T-301: 8 botones + ADC y latencia/desconexión.
- T-302: joystick analógico, eje X con calibración, zona muerta y saturación.
- T-401: serialización/parseo UART, pérdida/corrupción.
- T-402: dashboard HTTP local con información recibida por UART.
- T-501: secuencia completa sin PC corriendo DOOM.

Para cada ejecución agregar subsección con conexión, comando, logs y ubicación de foto/video; no inventar números.

## T-001 — Preflight de compilación upstream, F0.2

- Fecha y fuente: 2026-11-19, terminal local, proyecto `8da2f26`, PicoPlus `6fbb762cfde8f02f2848b5157ac9ac74bacf4844`.
- Placa/firmware previstos: Pico 2 + breakout DVI, target standalone `doom_tiny` shareware. Sin conexión física. `NOT-RUN-HW`.
- Comandos y resultado observado:

  ```text
  $ bash scripts/doctor.sh
  [MISSING] ninja
  [MISSING] picotool
  [WARN] PICO_SDK_PATH not set
  $ cd third_party/pico-doom
  $ bash ./adafruitdvisd-build.sh
  ERROR: PICO_SDK_PATH is not set.

  Set the toolchain paths first, for example:
      export PICO_SDK_PATH=$HOME/pico/pico-sdk
      export PICO_EXTRAS_PATH=$HOME/pico/pico-extras
      export PICO_PIO_USB_PATH=$HOME/pico/Pico-PIO-USB
  See README.md, section "Building".
  ```

- Esperado: configurar, enlazar ELF, producir mapa y UF2 del juego y de los datos. Observado: salida 1 en `pico-env.sh` antes de CMake. Estado `BLOCKED`. El mensaje enumera rutas genéricas; el perfil seleccionado no requiere Pico-PIO-USB.
- Siguiente paso: preparar SDK con TinyUSB y extras, verificar ARM GCC y picotool y repetir en una copia temporal según [F0](../03_FEASIBILITY.md#build-original-y-condiciones-para-avanzar).

## T-002 — Inspección estática de fuentes, F0.1

- Fecha y fuente: 2026-11-19, proyecto `8da2f26`, checkout PicoPlus fijado y árbol remoto de Thumby `77982bc3990a6b0c404d86280a9f36ae4d9e9cc9`. Sin placa/conexión. `NOT-RUN-HW`.
- Comandos: `git submodule status --recursive`, `stat -c '%s %n' third_party/pico-doom/doom1.whx`, `sha256sum third_party/pico-doom/doom1.whx`. Para Thumby, clon temporal con `--filter=blob:none --no-checkout`, seguido de `git ls-tree -r HEAD` y `git show HEAD:docs/BUILDING.md`.
- Esperado: localizar backend, entradas, estado de juego y árboles compilables. Observado: PicoPlus expone esas fuentes y WHX de 1 800 344 bytes. Thumby contiene docs, script y binarios; su guía referencia archivos fuente ausentes. Estado de la adaptación `PROPOSED`. Rutas y comparación en [F0](../03_FEASIBILITY.md).

## T-103 — Compilación del patrón ST7735, F1.1

- 2026-11-19. Rama `feature/F1.1-st7735-game` desde `d43419d`. Target `pico2_w`, firmware `display_probe`, sin placa conectada.
- Comando de configuración y build en [runbook](../05_RUNBOOK.md#dependencias-y-compilación-del-patrón). El primer intento de CMake falló al resolver GitHub para picotool. Se recuperó con la descarga autorizada a `/tmp`. Compilación final salida 0.
- `picotool info -a` identificó `pico2_w`, RP2350 ARM Secure, Pico SDK 2.3.1. Binario 23 856 B, UF2 48 640 B. Un buffer de ocho filas ocupa 2 560 B. `BUILD-PASS`.
- Evidencia local `/tmp/pico-display-final.log` y `/tmp/pico-display-uf2/display_probe.elf.map`. T-101 y T-102 siguen `NOT-RUN-HW`. Siguiente paso, patrón, foto/video y log CDC.

## T-202 — Compilación del motor y empaquetado, F2.1

- 2026-11-19. Base `d43419d`, upstream ThumbyDOOM `22070a1`, target `pico2_w`, sin placa/conexión física.
- Ejecutado `bash scripts/build-doom-st7735.sh /tmp/pico-game-deps/thumby /tmp/pico-game-build-final` con `PICO_SDK_PATH=/tmp/pico-game-deps/pico-sdk` y picotool compartido. El primer enlace falló por una pila de 8 KiB en SCRATCH_Y de 4 KiB y símbolos duplicados de temporización. Se cambió la integración CMake del driver a INTERFACE y se ajustó el tamaño de pila efectivo. La compilación también requirió incluir el typedef SDK para `uint`.
- El build final salió 0 y `picotool info -a` verificó board `pico2_w`, ARM Secure, SDK 2.3.1, firmware `0x10000000..0x1004382c` exclusivo. Binario 276 524 B y UF2 553 984 B. `BUILD-PASS`.
- `arm-none-eabi-size -A` reportó `.bss` 449 724 B (incluye zona DOOM de 160 KiB y buffer de 32 KiB), `.data` 5 572 B, zona de vectores 272 B, reserva de heap SDK 2 048 B y pilas reservadas de 4 096 y 2 048 B. Quedan 68 716 B entre `__end__` y el fin de la SRAM principal, antes de descontar la reserva de heap. No se midió uso pico de pila/zona ni FPS.
- Conversor host compilado con salida 0. `whd_gen DOOM1.WAD doom1.whd -no-super-tiny` produjo 2 073 708 B (`IWHD`, SHA-256 `2d4cb1629c8e6652d7c5fd830162a4015e1b51d3e0e8f630be7bcb9990dcfa80`). `picotool uf2 convert` y `python3 tests/check_game_uf2.py` verificaron con salida 0 el payload y que la región de datos `0x10100000..0x102fa500` con padding queda dentro de 4 MiB y separada del código. `HOST-TEST-PASS` para empaquetado.
- Log de build `/tmp/pico-game-build-final.log`, mapa bajo `/tmp/pico-game-build-final/build/thumbydoom.elf.map` y log del conversor `/tmp/pico-thumby-conversion.log`. Arranque, imagen, latencia y estabilidad quedan `NOT-RUN-HW`. T-201 se ejecuta tras la aprobación física del patrón.

## T-301 — Build y tramas del mando UART, F3.2

- 2026-11-20. Base `bf82a2b`, cambios locales en `feature/F3.2-uart-controller`, target Pico 2 W con Pico SDK 2.3.1. Sin placas conectadas durante las pruebas locales.
- `cmake --build build-controller --parallel 8` y `bash scripts/build-doom-st7735.sh build-game/thumby build-game/controller-release` finalizaron con salida 0. `picotool info -a` identificó ambas imágenes como `pico2_w` y RP2350 ARM Secure. Mando 15 360 B, juego 556 544 B. `BUILD-PASS`. Logs en `/tmp/pico-controller-build.log` y `build-game/controller-release.log`.
- `cc -std=c11 -Wall -Wextra -Werror tests/controller_link_test.c -o /tmp/pico-controller-link-test && /tmp/pico-controller-link-test` salió 0. Cubre CRC conocido, límites de eje, corrupción, datos con el byte de sincronía y recuperación tras perder un byte. `tests/check_game_uf2.py` confirmó juego en `0x10000000..0x10043e00` y datos en `0x10100000..0x102fa500` con contenido WHD íntegro. `HOST-TEST-PASS`.
- `NOT-RUN-HW` para el mando. Esperado, iniciar partida desde el menú, comprobar botones y giro y verificar liberación al perder enlace. Falta medir latencia física.

### Reportes del operador recuperados durante la revisión

- TFT de A: patrón visible reportado para firmware `bf82a2b`. Arranque de DOOM en A reportado después de cargar firmware y datos por BOOTSEL. Fuentes: [F1.1](../tasks/F1.1.md) y [F2.1](../tasks/F2.1.md).
- Mando B por UART: respuesta reportada tras cablear B GP0 → A GP1 y GND. Fuente: [F3.2](../tasks/F3.2.md), checkpoint `2b38984`. Conservar los reportes como evidencia preliminar. Quedan por registrar fotos o video, identificación individual, acción por acción y mediciones para `PASS-HW`.

## T-302 — Joystick analógico para el giro

- 2026-12-02. Base `f0757d4`, rama `feature/analog-joystick`, Pico SDK 2.3.1, target `pico2_w`. Sin placas conectadas.
- `cmake -S firmware/controller -B build-controller-OFF -G Ninja -DPICO_BOARD=pico2_w -DCMAKE_BUILD_TYPE=MinSizeRel` y la variante con `-DJOYSTICK_INVERT_X=ON` compilaron con salida 0; UF2 de 15 872 B en ambas y binarios distintos, lo que confirma que la opción llega al código. `BUILD-PASS`.
- `tests/controller_axis_test.c` con `JOYSTICK_INVERT_X=0` y `=1`, y `tests/controller_link_test.c`, salieron 0 con `-Wall -Wextra -Werror`. Cubren calibración de centro, zona muerta (ruido de ±160 cuentas da 0), saturación en extremos y margen de borde, simetría, signo, monotonicidad y rango ±100 para centros de 1024 a 3071. `HOST-TEST-PASS`.
- `NOT-RUN-HW`. Primer paso en placa: con el joystick suelto, energizar B y comprobar en partida que no gira; luego empujar a la derecha y a la izquierda, comprobar que el sentido coincide, que al soltar vuelve a neutro y que los ocho botones siguen funcionando mientras se gira.

## T-401 — Telemetría de nivel y score, F4.1

- 2026-11-27, base `2b38984`, rama `feature/F4.1-server-uart`, Pico 2 W como target, sin conexión física, Pico SDK 2.3.1.
- `cmake -S firmware/server -B build-server -DPICO_SDK_PATH=$HOME/pico/pico-sdk -Dpicotool_DIR="$PWD/build-display/_deps/picotool" -DCMAKE_BUILD_TYPE=MinSizeRel` y `cmake --build build-server --parallel 8` salieron 0. Log `/tmp/pico-server-build.log`. UF2 48 128 B.
- `PICO_SDK_PATH=$HOME/pico/pico-sdk CMAKE_PREFIX_PATH="$PWD/build-display/_deps/picotool" bash scripts/build-doom-st7735.sh build-game/thumby build-game/telemetry-release` salió 0. Log `build-game/telemetry-release.log`. UF2 557 568 B. El primer intento de SDK requirió apuntar al picotool local para evitar un fetch. `BUILD-PASS`.
- `cc -std=c11 -Wall -Wextra -Werror tests/telemetry_link_test.c -o /tmp/pico-telemetry-link-test && /tmp/pico-telemetry-link-test` salió 0 con los casos descritos en [F4.1](../tasks/F4.1.md). `HOST-TEST-PASS`.
- `NOT-RUN-HW`. Probar recepción con una partida real, comparar datos con el HUD y verificar timeout y recuperación al desconectar y volver a conectar la señal.

## T-402 — Dashboard local, F4.2

- 2026-11-27, base `18bb9de`, rama `feature/F4.2-server-dashboard`, target Pico 2 W, SDK 2.3.1, sin placa ni conexión física.
- `cmake -S firmware/server -B build-server-dashboard` y `cmake --build build-server-dashboard --parallel 8`, con SDK y picotool locales según T-401, salieron 0. También salió 0 el build `build-server-wifi-check` con `-DDOOM_WIFI_CONFIG` apuntando a un header temporal con datos ficticios. UF2 de 48 128 B sin configuración y 610 816 B con Wi-Fi. Logs `/tmp/pico-dashboard-build.log` y `/tmp/pico-dashboard-wifi-build.log`. `BUILD-PASS`.
- `node --check /tmp/pico-dashboard-check.js` sobre el JavaScript extraído y ejecución en Node con respuestas y DOM simulados verificaron actualización de métricas, score negativo y transiciones de espera, pérdida UART y fallo HTTP. Salida `Dashboard states passed`. `HOST-TEST-PASS`.
- `NOT-RUN-HW`. Comprobar URL anunciada por CDC, apertura de `/` y `/api/status` desde celular, coincidencia con estado real y recuperación tras desconexión de UART, según [guía](../../firmware/server/README.md#dashboard-wi-fi-local).

### Rediseño responsivo

- `BUILD-PASS` en la rama `feature/dashboard-redesign`. Ejecutar `cmake --build build-server --parallel 8` para el build sin Wi-Fi configurado. Para medir el dashboard incluido, configurar `build-server-dashboard` con `-DDOOM_WIFI_CONFIG` apuntando a un header con SSID ficticio y comparar la rama con su base `f0757d4` usando el mismo SDK y configuración. Medido con `arm-none-eabi-size build-server-dashboard/doom_server.elf` y `stat -c %s build-server-dashboard/doom_server.uf2`. La sección `text` pasó de 309 424 a 313 216 B (+3 792 B), `bss` quedó en 35 712 B y el UF2 pasó de 611 328 a 619 008 B (+7 680 B).
- `HOST-TEST-PASS` en Chromium con la página extraída del ELF y servida por un HTTP local de prueba. A 320, 390 y 1280 px se comprobó la distribución sin desbordamiento horizontal. Simular una partida con puntuación negativa, campos opcionales de rendimiento presentes, ausentes y nulos, espera con `connected:true, active:false`, pérdida UART con `connected:false`, error HTTP 503, JSON con esquema inválido y una petición sin respuesta durante cuatro segundos. Verificar que las lecturas se limpian y que se recuperan con la siguiente respuesta válida. También pasó la prueba C de codec y score de T-401.
- `NOT-RUN-HW`. Repetir la prueba de conexión y recuperación desde la URL anunciada por la Pico C.

## T-403 — Visualizador de inputs y telemetría v2, F5.3

- 2026-12-04, base `f0757d4`, rama `feature/controller-input-overlay`, target Pico 2 W, Pico SDK 2.3.1, `arm-none-eabi-gcc` 13.2.1, CMake 3.28.3, Node 22. Sin placa ni conexión física.
- `cmake -S firmware/server -B build-server` y `cmake --build build-server --parallel 8` salieron 0, con y sin `-DDOOM_WIFI_CONFIG` apuntando a un header con datos ficticios. Con Wi-Fi, el ELF pasa de 333 188 B a 341 468 B de `text` (+8 280 B, el script incrustado mide 7 058 B) y el UF2 de 658 944 B a 675 328 B. `bss` sin cambio. `BUILD-PASS`.
- `bash scripts/build-doom-st7735.sh <thumby 22070a1> <dir>` salió 0. `text` de 284 172 B a 284 444 B (+272 B), `bss` +12 B, UF2 557 056 B → 557 568 B. `BUILD-PASS`.
- `cc -std=c11 -Wall -Wextra -Werror` sobre `tests/telemetry_link_test.c`, `tests/input_hold_test.c` y `tests/controller_link_test.c`: salida 0. El primero también con `-fsanitize=address,undefined`. Cubre v2 con botones simultáneos, giro en ambos extremos y saturación, mando desconectado con bytes limpios, corrupción del byte de botones, aceptación de v1 y v1/v2 seguidos con basura intermedia. `HOST-TEST-PASS`.
- `node tests/input_overlay_test.js`: `input overlay tests passed`. Comprueba que el orden de botones coincide con `controller_link.h`, botones simultáneos, retenidos, giro −100/0/+100, entradas fuera de rango y limpieza al perder mando, GAME, HTTP o con GAME v1, y reconexión. `HOST-TEST-PASS`.
- Verificación de la ruta embebida: `dashboard.c` compilado en host con stubs de lwIP generó los JSON de cada estado (respuesta máxima < 400 B de 512 disponibles) y el cuerpo servido en `/input-overlay.js` fue idéntico al archivo fuente. La página y el script extraídos del firmware se cargaron en Chrome headless a 390×844 y 1280×800 con un servidor local simulado: menú, partida, mando desconectado, GAME v1, UART caído y HTTP 503 mostraron el estado esperado sin errores de JavaScript. Verificación ad hoc en `/tmp`, no incluida en el repositorio. `HOST-TEST-PASS`.
- `python3 tests/input_tap_visibility_sim.py` estimó la visibilidad de toques breves con la cadencia actual. Sin retención: 30 ms → 3,5 %, 100 ms → 9,9 %, 250 ms → 23,6 %. Con latch en GAME y retención de 1000 ms: 95,5–100 %. Con 1500 ms: 100 % en todos los casos simulados. Modelo, no medición.
- `NOT-RUN-HW`. Seguir la [prueba en placa](../../firmware/server/README.md#visualizador-de-inputs) y registrar video del dashboard junto al mando y el log CDC de C.

### Integración con el rediseño (merge de `main` `f6de300`)

- 2026-12-04, merge de `origin/main` en `feature/controller-input-overlay` sin reescribir `830747e`. Conflictos resueltos en `dashboard.c` (página de la PR #3 conservada; overlay montado en `#controller-panel`), `06_PROTOCOL.md`, `RESULTS.md` y el README de SERVER, con el texto de ambos lados. `link.h` y la trama v2 sin cambios.
- `cc -std=c11 -Wall -Wextra -Werror` sobre `tests/telemetry_link_test.c`, `tests/input_hold_test.c` y `tests/controller_link_test.c`: salida 0. `node tests/input_overlay_test.js`: `input overlay tests passed`. `HOST-TEST-PASS`.
- SERVER sin Wi-Fi y con `-DDOOM_WIFI_CONFIG` (header ficticio): salida 0. Con Wi-Fi, `text` 336 980 B en `main` → 345 508 B tras el merge (+8 528 B), `bss` 35 752 B en ambos, UF2 666 624 B → 683 520 B. GAME con `scripts/build-doom-st7735.sh`: salida 0, sin cambios respecto a T-403. `BUILD-PASS`.
- Página y script extraídos de `dashboard.c` y servidos por un HTTP local con respuestas simuladas, en Chrome headless a 320, 390 y 1280 px: espera sin datos del mando (panel oculto), espera con mando, partida con botones, retenidos y giro, mando desconectado, UART caída, HTTP 503 y recuperación. El panel se muestra con el primer `controller_connected` y en cada pérdida apaga botones y centra el giro. `fps`/`frame_ms` siguen leyéndose por la página. Sin desbordamiento horizontal ni errores de JavaScript. `HOST-TEST-PASS`.
- `NOT-RUN-HW`.

## T-404 — FPS y métricas en el servidor, F4.3

- 2026-12-04, rama `feature/fps-metricas` apilada sobre `feature/controller-input-overlay`, con el merge de `main` de F5.3 (`14ba77c`). Target Pico 2 W, Pico SDK 2.3.1 (`079c6f3`), ARM GCC 15.2 (`15_2_Rel1` del SDK), picotool 2.3.1 y ThumbyDOOM `22070a1`. Sin placa ni conexión física.
- Pruebas host, con `-std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all`. `telemetry_link_test`, `frame_meter_test`, `status_json_test`, `input_hold_test` y `controller_link_test` salieron 0.
  - `telemetry_link_test` suma a las pruebas de F5.3 los bytes 21–24 en little-endian, el ida y vuelta de valores medidos, `0xFFFE` frente a `0xFFFF` y el rechazo de un byte de métrica corrupto.
  - El medidor se probó con intervalos sintéticos de 50 ms (20.0 FPS), 58.8 ms (17.0 FPS, 58.8 ms), irregulares (4.0 FPS) y 30.3 ms (33.0 FPS). También caducidad exacta a 3 s, reinicio tras pausa, un cuadro lento (0.4 FPS), saturación en `0xFFFE` y tiempo mayor que 2³² µs.
  - `status_json_test` verifica número con un decimal, `null` sin medición, con trama v1 decodificada y con enlace vencido, peor caso de longitud y búfer insuficiente.
  - `HOST-TEST-PASS`.
- La respuesta completa de `/api/status` en el peor caso, con cabecera, campos del mando y métricas, ocupa 378 B de los 512 que reserva `dashboard.c`.
- `node tests/input_overlay_test.js` de F5.3 sigue pasando. La página del rediseño se extrajo de `dashboard.c` y se sirvió con el `input-overlay.js` real y respuestas simuladas de `/api/status`. Chromium headless 1243 leyó el DOM tras 3 s en cada caso:
  - partida con 17.3 FPS: `fps` 17.3, `frame_ms` 57.8 y score 630;
  - `fps: null` y campos ausentes: «—» en ambas casillas, sin afectar el score;
  - espera: 20.5 / 48.8 FPS y «Esperando una partida»;
  - UART caída y HTTP 500: «—», panel del mando oculto y su mensaje de estado.

  `HOST-TEST-PASS`.
- Builds con `PICO_SDK_PATH=$HOME/.pico-sdk/sdk/2.3.1`, `PICO_TOOLCHAIN_PATH=$HOME/.pico-sdk/toolchain/15_2_Rel1` y picotool local, todos con salida 0. Comparados con la base `14ba77c` y la misma herramienta. `BUILD-PASS`.

  | Firmware | Base `14ba77c` | Esta rama |
  | --- | --- | --- |
  | GAME, `build-doom-st7735.sh` (bin / UF2) | 280 300 / 561 152 B | 280 588 / 562 176 B |
  | GAME `.bss` | 452 320 B | 452 352 B |
  | SERVER sin Wi-Fi (bin) | 24 472 B | 24 664 B |
  | SERVER con Wi-Fi ficticio (bin) | 317 916 B | 318 476 B |

  `__flash_binary_end` de GAME quedó en `0x1004480c`, antes de los datos en `0x10100000`. SERVER compiló sin warnings. Los 8 warnings de GAME son los mismos de la base y vienen del upstream.
- `NOT-RUN-HW`. Falta comparar el FPS reportado con un conteo físico, como video con cronómetro o analizador en CS de la TFT. También falta verificar `fps: null` al retirar A → C, la recuperación al reconectar y que A siga jugando sin C.

## Red directa para la demo

- `BUILD-PASS`. En el árbol integrado con el joystick, SERVER compiló en modo AP (`-DDOOM_WIFI_AP=ON`, header local con clave de demo) y en modo cliente (`-DDOOM_WIFI_AP=OFF`, header ficticio). El ELF de AP contiene el arranque del punto de acceso, el servidor DHCP y las rutas HTTP. Véase [la guía de SERVER](../../firmware/server/README.md#red-directa-para-la-demo) para reproducir el build.
- `HOST-TEST-PASS`. Pasaron los tests C de eje, UART del mando, retención, telemetría, medidor de cuadros y JSON con `cc -std=c11 -Wall -Wextra -Werror`, y `node tests/input_overlay_test.js`.
- `NOT-RUN-HW`. Confirmar asociación WPA2, asignación DHCP, apertura de `http://192.168.4.1/` y telemetría en vivo con las tres placas.
