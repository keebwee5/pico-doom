# Pico DOOM

**Una consola de DOOM shareware con tres Raspberry Pi Pico 2 W.**

El juego corre en la consola y se muestra en una TFT ST7735. Un mando físico se comunica con la placa de juego por UART. Una tercera Pico recibe el estado de la partida, calcula la puntuación y sirve un dashboard que se puede abrir desde un teléfono o una laptop en la misma red Wi-Fi.

## Arquitectura

```mermaid
flowchart LR
    B["Pico B · CONTROLLER"] -->|UART| A["Pico A · GAME"]
    A -->|SPI| D["TFT ST7735"]
    A -->|UART| C["Pico C · SERVER"]
    C -->|HTTP por Wi-Fi local| E["Navegador"]
```

| Placa | Función | Guía |
| --- | --- | --- |
| **A · GAME** | Ejecuta DOOM, presenta la imagen en la TFT de 160 × 128 en paisaje y envía el estado de la partida. | [Firmware de juego](firmware/game/README.md) |
| **B · CONTROLLER** | Lee ocho botones y un potenciómetro para el giro horizontal. | [Montaje y controles](firmware/controller/README.md) |
| **C · SERVER** | Recibe telemetría por UART, calcula el score y ofrece un dashboard HTTP en la red local. | [Servidor y Wi-Fi](firmware/server/README.md) |

El dashboard muestra mapa, vida, armadura, bajas, objetos, secretos, tiempo, puntuación y los FPS con que GAME actualiza la pantalla. La consola puede ejecutar el motor sin una PC. El dashboard requiere una red Wi-Fi local de 2.4 GHz para conectar la Pico C y el navegador. Consulta el [protocolo de telemetría](docs/06_PROTOCOL.md) para el formato de trama, el timeout y la fórmula de puntuación.

## Compilar y probar

1. **Clona el repositorio e inicializa sus dependencias.**

   ```bash
   git clone --recurse-submodules https://github.com/keebwee5/pico-doom.git
   cd pico-doom
   bash scripts/doctor.sh
   ```

2. **Prepara el entorno.** Usa Pico SDK 2.3.1, CMake, una toolchain ARM para Pico, Python 3 y picotool. Configura `PICO_SDK_PATH` y sigue las instrucciones para compilar el patrón TFT, el juego y sus datos por separado. [Guía de compilación](docs/05_RUNBOOK.md)
3. **Verifica el pinout antes de alimentar las placas.** Confirma la variante de la TFT, la alimentación de la retroiluminación y el GND común que requieren los enlaces UART. Carga cada UF2 en la placa correspondiente mediante BOOTSEL. [Hardware y conexiones](docs/02_HARDWARE.md)
4. **Configura el dashboard.** Compila SERVER con el encabezado Wi-Fi local. Tras arrancar la Pico C, abre el puerto USB CDC y busca la línea `Dashboard: http://<IP>/`. Abre esa dirección desde un equipo en la misma red. [Guía de SERVER](firmware/server/README.md#dashboard-wi-fi-local)

El repositorio incluye el código y los archivos fuente de CMake. Obtén el WAD shareware legalmente y mantén en local los datos de juego, los UF2, las salidas de compilación y el encabezado de credenciales. Las referencias del motor y sus licencias se documentan por separado. [Fuentes y licencias de terceros](docs/REFERENCES.md)

## Validación y trabajo pendiente

El firmware se ha compilado y las pruebas de host cubren el enlace del mando y la telemetría. El operador reportó imagen y mando en placa. Quedan pendientes las mediciones de rendimiento, la validación del dashboard en la red local y la prueba completa de las tres placas. [Estado del proyecto](docs/INDEX.md) · [Resultados de pruebas](docs/tests/RESULTS.md)

Las próximas mejoras son FPS y métricas de rendimiento en el servidor, giro con joystick analógico, visualización de entradas en vivo y rediseño del dashboard.

## Repositorio

| Ruta | Contenido |
| --- | --- |
| `firmware/` | Juego, mando, servidor, controlador de pantalla y protocolos. |
| `tests/` | Pruebas de enlace en host y verificación de artefactos del juego. |
| `scripts/` | Diagnóstico del entorno y compilación de GAME. |
| `third_party/` | Referencia upstream fijada como submódulo. |
| `docs/` | Pinout, arquitectura, decisiones técnicas, compilación y resultados. |

## Equipo

Angel Rugerio Jiménez · Axel García Arellano · Diego Navarro Sánchez · Yohualli Ollin Luna Reyes
