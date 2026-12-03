# Pico DOOM · Guía para explicar y demostrar el prototipo

**Equipo:** Angel Rugerio, Axel García, Diego Navarro y Yohualli Luna.

El prototipo ejecuta DOOM shareware en una Raspberry Pi Pico 2 W y muestra el juego en una TFT de 1.8 pulgadas. Una segunda Pico 2 W lee el mando físico. En el montaje, el operador reportó que se veía el patrón de prueba, que DOOM arrancó y que el mando funcionó tras revisar el enlace entre placas. La tercera Pico, prevista para telemetría, puntuación y un dashboard Wi-Fi, queda para la siguiente fase.

## Cómo lo construimos

| Etapa | Qué hicimos | Qué nos permitió comprobar |
| --- | --- | --- |
| 1. Elegir el motor | Revisamos PicoPlus, cuya salida original usa HSTX para video digital. Elegimos adaptar ThumbyDOOM porque su motor para RP2350 ya compone una imagen de 128 × 128 y usa una pantalla SPI. | Podíamos conservar el motor y adaptar el transporte de píxeles al controlador ST7735. |
| 2. Probar la pantalla por separado | Compilamos `display_probe.uf2` con Pico SDK. Dibuja barras de color, bordes, un marcador de orientación, un gradiente y un rectángulo móvil. | El patrón observado coincidió con lo esperado. Eso permitió comprobar colores, orientación y área visible antes de introducir el juego. |
| 3. Integrar DOOM | Conservamos el render del port y enviamos sus cuadros RGB565 al driver ST7735. Los 128 × 128 píxeles se centran en la TFT de 160 × 128, con 16 columnas negras a cada lado. | El operador vio DOOM después de cargar el motor y los datos. La demo automática usa entradas grabadas que el motor reproduce y renderiza en tiempo real. |
| 4. Conectar el mando | La Pico B lee ocho pulsadores y un potenciómetro. Envía el estado a la Pico A por UART. El motor transforma los cambios en eventos de movimiento, disparo, uso, arma y menú. | El operador reportó que el mando funcionó. Falta registrar en video la prueba y verificar cada acción, la desconexión y la latencia. |

[Auditoría del motor](03_FEASIBILITY.md) · [Decisión de adaptación y revisión de upstream](adr/0002-minimum-playable-game.md) · [Pruebas](tests/RESULTS.md)

### Qué se carga en la Pico A

`thumbydoom.uf2` contiene el motor adaptado, el driver de pantalla y, en el build actual, el receptor del mando. `doom1-data.uf2` contiene los recursos de DOOM shareware procedentes de un WAD convertido al formato comprimido que espera el port. Se escriben mediante BOOTSEL en sesiones separadas. El motor y los recursos ocupan regiones distintas de la misma flash. Eso permite actualizar el firmware del juego aprovechando los datos instalados. [Procedimiento de compilación y carga](05_RUNBOOK.md) · [Procedencia del shareware](REFERENCES.md)

## Por qué elegimos una TFT ST7735 por SPI frente a I²C

**TFT LCD describe la pantalla. SPI e I²C son interfaces de comunicación.** Elegimos el módulo TFT ST7735 de 160 × 128 porque estaba disponible, muestra color y su interfaz SPI tiene margen para enviar cuadros completos con frecuencia. También coincidía con el tipo de salida del port que adaptamos. En este módulo, las etiquetas `SCL` y `SDA` corresponden al reloj y al dato de SPI. `CS` selecciona la pantalla y `DC` distingue comandos de datos. [Cableado del módulo](02_HARDWARE.md)

I²C tiene la ventaja de usar dos líneas de señal y compartir el bus entre dispositivos con direcciones distintas. Es adecuado para muchos sensores y para pantallas que actualizan menos píxeles o cambian con menor frecuencia. Para comparar de forma justa, supongamos que ambas interfaces deben enviar **el mismo cuadro completo de 160 × 128 en RGB565**. Son **40 960 bytes o 327 680 bits** por cuadro.

| Interfaz del ejemplo | Tasa usada en el cálculo | Tiempo mínimo para transmitir un cuadro |
| --- | ---: | ---: |
| SPI del prototipo | 8 Mbit/s con reloj solicitado de 8 MHz | 41 ms |
| I²C Fast-mode | 400 kbit/s | 819 ms |
| I²C Fast-mode Plus | 1 Mbit/s, si ambos extremos lo admiten | 328 ms |

La cuenta divide los bits del cuadro entre la tasa del enlace. Es una **estimación del tiempo de transferencia**, sin comandos, render ni bits de dirección y confirmación de I²C. Los 41 ms equivalen a unos 24 cuadros completos por segundo como límite ideal del ejemplo. El juego transmite una región de 128 × 128 durante la partida, por lo que el cálculo de pantalla completa sirve para comparar buses. El FPS real aún debe medirse. [Configuración del driver](../firmware/game/display/CMakeLists.txt) · [Especificación I²C de NXP](https://www.nxp.com/docs/en/user-guide/UM10204.pdf)

**Respuesta breve para el profe:** «DOOM cambia gran parte de la imagen en cada cuadro. Con la TFT SPI podemos mandar muchos más píxeles por segundo que con I²C a 400 kbit/s. El costo son más líneas de señal, pero tenemos GPIO disponibles y ganamos margen para mostrar movimiento a color».

## Cómo viaja una acción desde el mando

```text
Botones y potenciómetro → Pico B → UART → Pico A → SPI → pantalla ST7735
```

Los pulsadores usan pull-ups internos. Al cerrar un pulsador, el GPIO se conecta a tierra y la Pico lo lee como activo. El firmware exige 8 ms de estabilidad para filtrar rebotes. El ADC lee el potenciómetro, calibra su centro al encender y aplica una zona muerta para que pequeñas variaciones alrededor del centro no produzcan giro.

La Pico B transmite el estado cada 10 ms a 115200 baudios. Cada trama incluye un byte de sincronía, una máscara de botones, el giro y un CRC que detecta errores de transmisión. La Pico A recibe por GP1 desde GP0 de B, con tierra común. Si pasan 120 ms sin una trama válida, el receptor neutraliza los controles en el siguiente sondeo del motor. Elegimos UART para trabajar con una señal y tierra entre las placas. USB HID habría requerido implementar un dispositivo USB en B y un host en A, además de gestionar su alimentación y software. [Protocolo](06_PROTOCOL.md) · [Decisión UART](adr/0003-uart-controller.md)

## Reparto sugerido para exponer entre cuatro

1. **Objetivo y arquitectura.** Explica qué hace cada Pico, qué funciona hoy y qué se reserva para el servidor.
2. **Pantalla y elección del bus.** Muestra la TFT, explica RGB565 y usa la comparación de 41 ms frente a 819 ms para justificar SPI.
3. **Motor y memoria.** Explica por qué se adaptó ThumbyDOOM, cómo se coloca la imagen en pantalla y para qué sirve cada UF2. Aclara que el motor se reutilizó y que el trabajo del proyecto fue integrar pantalla, recursos y mando.
4. **Mando y demo.** Explica antirrebote, ADC y UART. Abre el menú, inicia una partida con FIRE y demuestra movimiento, giro y disparo. Si el tiempo alcanza, usa una puerta y cambia de arma cuando haya más de una disponible.

## Qué podemos afirmar ante el profe

- **Observado en el montaje, según el operador.** El patrón se mostró como se esperaba, DOOM arrancó y el mando respondió.
- **Verificado localmente.** Compilaron los dos firmwares para Pico 2 W. Las pruebas verificaron el empaquetado y la separación de los dos UF2 de juego, así como la recuperación del parser UART tras corrupción o pérdida de bytes.
- **Pendiente de medir o implementar.** FPS, latencia del mando, prueba de desconexión, audio y guardado. Telemetría, score y dashboard corresponden a la tercera Pico. [Registro de pruebas](tests/RESULTS.md) · [Ficha del mando](tasks/F3.2.md)
