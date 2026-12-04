# Pico C — receptor de telemetría

Con el SDK 2.3.1 y picotool disponibles:

```bash
cmake -S firmware/server -B build-server -DPICO_SDK_PATH=/ruta/pico-sdk
cmake --build build-server --parallel 8
```

1. En BOOTSEL, cargar `build-server/doom_server.uf2` a C y el [firmware de GAME](../../docs/05_RUNBOOK.md#firmware-de-juego-y-datos-separados) reconstruido con telemetría a A. Conservar los datos shareware que A ya tiene.
2. Con las placas apagadas, unir A GP0 (pin 1) con C GP1 (pin 2) y GND de A con GND de C (pin 3 disponible). Conservar B GP0 → A GP1. Alimentar las tres por USB independiente.
3. Abrir el puerto USB CDC de C. El nombre suele ser `/dev/ttyACM0` en Linux, aunque puede variar. Arrancar una partida desde el mando y comprobar mapa, vida, armadura, contadores, tiempo y score. Desconectar solo la señal A → C para observar `GAME offline`, reconectar para verificar recuperación y jugar con C desconectada para comprobar autonomía de A.
4. Las líneas de CDC incluyen `fps=` y, en partida, `frame_ms=`, medidos por A sobre los cuadros enviados a la TFT. `n/a` indica que todavía no hay una ventana completa o que A tiene firmware con telemetría v1. Actualizar C antes que A, porque un C anterior descarta las tramas v2 ([compatibilidad](../../docs/06_PROTOCOL.md#compatibilidad-con-la-versión-1)).

Protocolo y cálculo en [06_PROTOCOL](../../docs/06_PROTOCOL.md). Cableado en [02_HARDWARE](../../docs/02_HARDWARE.md).

## Dashboard Wi-Fi local

C se conecta a una red Wi-Fi de 2.4 GHz existente con DHCP. Usa una red local que permita comunicación entre clientes. El teléfono o la laptop deben estar en esa misma red.

1. Guarda un archivo `pico-server-wifi.h` fuera del repositorio. Usa estos nombres y sustituye los ejemplos por los valores de tu red. Para una red abierta, usa una contraseña vacía.

   ```c
   #define DOOM_WIFI_SSID "SSID_DE_TU_RED"
   #define DOOM_WIFI_PASSWORD "CLAVE_DE_TU_RED"
   ```

2. Compila con el header local y carga el UF2 de esta compilación únicamente a C. El binario contiene las credenciales. Guárdalo localmente.

   ```bash
   cmake -S firmware/server -B build-server-wifi \
     -DPICO_SDK_PATH=/ruta/pico-sdk \
     -DDOOM_WIFI_CONFIG=/ruta/absoluta/pico-server-wifi.h
   cmake --build build-server-wifi --parallel 8
   ```

3. Abre el USB CDC de C y espera `Dashboard: http://<IP>/`. El servidor vuelve a anunciar su IP cada 10 s mientras está conectado. Abre esa dirección en el navegador.
4. Inicia una partida. Comprueba que el mapa, la vida, los contadores, el score, los FPS y el tiempo de cuadro se actualizan. Para inspeccionar la respuesta JSON, abre `http://<IP>/api/status`. `fps` y `frame_ms` aparecen también en espera y valen `null` sin medición o sin enlace. Retira y vuelve a colocar la señal UART para ver el cambio de estado del enlace.

Con GAME v2, cada snapshot añade una línea `seq=N pad=on buttons=0x.. latched=0x.. turn=N` o `seq=N pad=off`. Sirve para comparar el estado del mando sin abrir el navegador.

Si solo aparecen líneas `seq=...`, busca una línea `Wi-Fi:` en el mismo puerto. El firmware informa el estado al cambiar y lo repite cada 10 s. `network not found` indica que C no encontró la red de 2.4 GHz configurada, `authentication failed` indica rechazo al autenticarse, y `waiting for DHCP` indica que el punto de acceso aún no le asigna IP. `disabled (no Wi-Fi configuration)` identifica el build sin credenciales. Los mensajes no incluyen SSID ni contraseña.

### Vista e integración

El HTML, CSS y JavaScript se compilan en `page[]` de [dashboard.c](dashboard.c) y se sirven juntos desde `/`. El mapa identifica el nivel como `E1M1`, el tiempo se muestra en minutos y segundos, y los valores indisponibles aparecen como `—`. El panel de rendimiento acepta los campos opcionales `fps` y `frame_ms` si llegan como números. El contenedor `#controller-panel` queda oculto hasta que `/api/status` trae el primer `controller_connected`; desde entonces muestra el [visualizador del mando](#visualizador-de-inputs) y sus estados de pérdida.

En celular y laptop, abre la URL anunciada por CDC. Comprueba la espera en el menú, inicia una partida y después desconecta solo la señal UART de GAME para ver el aviso y el borrado de lecturas. Restablece UART y, con la página abierta, corta temporalmente el acceso a la Pico C para comprobar el aviso HTTP y la recuperación automática.

### Red directa para la demo

Usa este modo si la red disponible requiere una cuenta institucional o impide la comunicación entre clientes. La Pico C crea una red propia de 2.4 GHz con WPA2 Personal. El teléfono o la laptop recibe una dirección por DHCP y accede al dashboard en `http://192.168.4.1/`. La red es local y el dispositivo puede indicar que está sin Internet.

1. Crea un header local para la demo con `DOOM_WIFI_SSID` y `DOOM_WIFI_PASSWORD` como en la sección anterior. Usa un nombre propio y una contraseña de 8 a 63 caracteres ASCII.
2. Compila en un directorio separado y carga el UF2 solo en la Pico C.

   ```bash
   cmake -S firmware/server -B build-server-ap \
     -DPICO_SDK_PATH=/ruta/pico-sdk \
     -DDOOM_WIFI_AP=ON -DDOOM_WIFI_CONFIG=/ruta/pico-demo-wifi.h
   cmake --build build-server-ap --parallel 8
   ```

3. Únete a la red de la Pico C y abre la URL que anuncia por USB CDC. Comprueba que el cliente recibe una IP `192.168.4.x`. Con GAME enlazado por UART, inicia una partida y verifica mapa, FPS y mando.

El modo cliente sigue disponible con `DOOM_WIFI_AP=OFF` (valor predeterminado). El servidor DHCP del AP deriva del [ejemplo de Raspberry Pi](https://github.com/raspberrypi/pico-examples/tree/0d62f75bafc2c8120d3276c3343d1a9195e909e9/pico_w/wifi/access_point/dhcpserver), con su licencia MIT en los archivos fuente.

## Visualizador de inputs

El dashboard muestra W, A, S, D, Disparo, Usar, Arma y Menú, y una barra con el giro horizontal centrado. Un botón pulsado se pinta en naranja. Un botón soltado que se vio en los últimos 1500 ms se pinta atenuado, para que los toques breves no se pierdan entre consultas. El estado del componente indica `Mando conectado`, `Mando desconectado`, `GAME sin señal UART`, `GAME no envía datos del mando` (GAME con trama v1) o `Sin conexión con la Pico C`. En todos los casos de pérdida se apagan los botones y el giro vuelve al centro. Campos y retención en [06_PROTOCOL](../../docs/06_PROTOCOL.md#http-local-del-servidor).

**Archivos.** La lógica visual está en `web/input-overlay.js`, que expone `PicoInputOverlay.mount(elemento)` con `update(estado)` y `clear(motivo)`. Inyecta sus propios estilos con prefijo `.pio` y variables `--pio-*` para que la página principal pueda cambiar los colores. La página monta el componente en `#controller-panel`, carga `/input-overlay.js` y llama a `update` o `clear('http')` en cada consulta. Los colores del panel toman las variables del tema (`--panel`, `--accent`, `--ink`, `--muted`) mediante `--pio-*`. Si el script no carga, la página sigue funcionando sin el visualizador.

**Incrustación en el firmware.** `CMakeLists.txt` lee `web/input-overlay.js` al configurar, le antepone la cabecera HTTP y genera `input_overlay_js.h` en el directorio de compilación como arreglo de bytes. `dashboard.c` lo sirve en `/input-overlay.js` desde flash, sin copias en RAM. Al editar el `.js`, CMake se reconfigura solo en el siguiente `cmake --build`. No hay dependencias de Internet.

**Pruebas host.**

```bash
node tests/input_overlay_test.js
cc -std=c11 -Wall -Wextra -Werror tests/input_hold_test.c -o /tmp/pico-input-hold-test && /tmp/pico-input-hold-test
python3 tests/input_tap_visibility_sim.py
```

**Prueba en placa.** Con GAME, CONTROLLER y SERVER actualizados y la página abierta:

1. En el menú, pulsar cada botón por separado y comprobar que se enciende el indicador correcto. Mantener W + Disparo a la vez.
2. Girar a la izquierda y a la derecha hasta el tope y soltar. La marca debe ir al extremo correspondiente y volver al centro.
3. Dar un toque muy breve a Usar. Debe aparecer al menos atenuado.
4. Desconectar solo la señal B → A. En menos de 2 s debe aparecer `Mando desconectado` con todo apagado. Reconectar y comprobar que vuelve.
5. Desconectar solo A → C para ver `GAME sin señal UART`, y apagar C para comprobar que el juego sigue.
