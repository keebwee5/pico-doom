# Pico C — receptor de telemetría

Con el SDK 2.3.1 y picotool disponibles:

```bash
cmake -S firmware/server -B build-server -DPICO_SDK_PATH=/ruta/pico-sdk
cmake --build build-server --parallel 8
```

1. En BOOTSEL, cargar `build-server/doom_server.uf2` a C y el [firmware de GAME](../../docs/05_RUNBOOK.md#firmware-de-juego-y-datos-separados) reconstruido con telemetría a A. Conservar los datos shareware que A ya tiene.
2. Con las placas apagadas, unir A GP0 (pin 1) con C GP1 (pin 2) y GND de A con GND de C (pin 3 disponible). Conservar B GP0 → A GP1. Alimentar las tres por USB independiente.
3. Abrir el puerto USB CDC de C. El nombre suele ser `/dev/ttyACM0` en Linux, aunque puede variar. Arrancar una partida desde el mando y comprobar mapa, vida, armadura, contadores, tiempo y score. Desconectar solo la señal A → C para observar `GAME offline`, reconectar para verificar recuperación y jugar con C desconectada para comprobar autonomía de A.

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
4. Inicia una partida. Comprueba que el mapa, la vida, los contadores y el score se actualizan. Para inspeccionar la respuesta JSON, abre `http://<IP>/api/status`. Retira y vuelve a colocar la señal UART para ver el cambio de estado del enlace.

Si solo aparecen líneas `seq=...`, busca una línea `Wi-Fi:` en el mismo puerto. El firmware informa el estado al cambiar y lo repite cada 10 s. `network not found` indica que C no encontró la red de 2.4 GHz configurada, `authentication failed` indica rechazo al autenticarse, y `waiting for DHCP` indica que el punto de acceso aún no le asigna IP. `disabled (no Wi-Fi configuration)` identifica el build sin credenciales. Los mensajes no incluyen SSID ni contraseña.

### Vista e integración

El HTML, CSS y JavaScript se compilan en `page[]` de [dashboard.c](dashboard.c) y se sirven juntos desde `/`. El mapa identifica el nivel como `E1M1`, el tiempo se muestra en minutos y segundos, y los valores indisponibles aparecen como `—`. El panel de rendimiento acepta los campos opcionales `fps` y `frame_ms` si llegan como números. El contenedor `#controller-panel` queda oculto hasta que se monte el visualizador del mando.

En celular y laptop, abre la URL anunciada por CDC. Comprueba la espera en el menú, inicia una partida y después desconecta solo la señal UART de GAME para ver el aviso y el borrado de lecturas. Restablece UART y, con la página abierta, corta temporalmente el acceso a la Pico C para comprobar el aviso HTTP y la recuperación automática.
