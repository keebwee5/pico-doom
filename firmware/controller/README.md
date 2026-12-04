# Pico B · Mando para DOOM

Compilar con Pico SDK 2.3.1 y `PICO_SDK_PATH` configurado. Si picotool ya está compilado, se puede indicar su directorio con `-Dpicotool_DIR=/ruta/a/picotool`.

```sh
cmake -S firmware/controller -B build-controller -DPICO_BOARD=pico2_w -DCMAKE_BUILD_TYPE=MinSizeRel
cmake --build build-controller --parallel 8
```

Si el giro queda al revés, añadir `-DJOYSTICK_INVERT_X=ON` al primer comando y recompilar.

Pruebas host del eje (centro, extremos, simetría, signo, ruido e inversión):

```sh
for inv in 0 1; do cc -std=c11 -Wall -Wextra -Werror -DJOYSTICK_INVERT_X=$inv tests/controller_axis_test.c -o /tmp/axis$inv && /tmp/axis$inv; done
cc -std=c11 -Wall -Wextra -Werror tests/controller_link_test.c -o /tmp/link && /tmp/link
```

Cargar `build-controller/doom_controller.uf2` en B y el UF2 de juego con soporte de mando en A. Usar el [cableado de hardware](../../docs/02_HARDWARE.md). El giro usa el eje X de un joystick analógico con resorte (VRx a GP26, +V a 3V3, Y y SW sin conectar); dejarlo suelto al encender B para calibrar el centro. MENU abre el menú, W/S y A/D lo navegan, FIRE selecciona y USE acepta avisos de sí/no. En partida W/S avanzan y retroceden, A/D desplazan lateralmente, FIRE dispara, USE interactúa y WEAPON avanza al siguiente arma. El joystick gira de forma proporcional fuera de la zona muerta: a la derecha gira a la derecha y al soltarlo vuelve a neutro. La lógica del eje está en `joystick_axis.h`; la trama Controller→Game no cambia.
