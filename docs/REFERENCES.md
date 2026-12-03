# Referencias y procedencia

| Fuente | Versión auditada / localizada | Licencia y alcance |
| --- | --- | --- |
| [PicoPlus pico-doom](https://github.com/PicoPlus-devel/pico-doom/tree/6fbb762cfde8f02f2848b5157ac9ac74bacf4844) | `6fbb762cfde8f02f2848b5157ac9ac74bacf4844`, 2026-11-18. Motor candidato, HSTX, audio HDMI/I2S, HID y WHX | `COPYING.md` incluye GPL v2; revisar cabeceras y avisos vendorizados por separado antes de distribuir |
| [RP2040 DOOM](https://github.com/kilograham/rp2040-doom/tree/29a453c980918a03e40fc8b69b024e7a3bdb5dc2) | `29a453c980918a03e40fc8b69b024e7a3bdb5dc2` observado como HEAD remoto. README explica origen en Chocolate Doom y objetivo VGA 320×200 | GPL v2 según repositorio. SHA de referencia consultado, sin afirmar que sea el punto de bifurcación |
| [Thumby Color DOOM](https://github.com/Monstayoung/RP2350_Thumby_Color_DOOM/tree/77982bc3990a6b0c404d86280a9f36ae4d9e9cc9) | `77982bc3990a6b0c404d86280a9f36ae4d9e9cc9`, 2026-03-01. Árbol sin CMakeLists ni fuentes del firmware que describe la guía | El árbol incluye LICENSE GPL v2. No se pudo auditar la procedencia completa del binario ni sus datos |
| [Pico SDK](https://github.com/raspberrypi/pico-sdk/tree/2.3.1) | 2.3.1, `079c6f39023649b154152db30f1d781e884879bc`, candidato para el build | BSD-3-Clause para el SDK; dependencias con avisos propios |
| [pico-extras](https://github.com/raspberrypi/pico-extras) | Checkout externo requerido por upstream. SHA de CI no declarado en el flujo inspeccionado | Pendiente de fijar y revisar en el build de F0.2 |
| [tusb_xinput](https://github.com/PicoPlus-devel/tusb_xinput/tree/8b4920c551898ebf6637ed866687f9f1b891d8df) | Submódulo inicializado en `8b4920c551898ebf6637ed866687f9f1b891d8df` | MIT según LICENSE del submódulo, copyright Ryan Wendland |
| [Raspberry Pi Pico series](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html) | Especificaciones de Pico 2 W | Documentación oficial |
| DOOM shareware | WHX incluido en el checkout de PicoPlus. SHA-256 `87ea79020578fa2e72fc204f67ff2ce45bd73a266a369670da7a019028b0d893` | Verificar términos del WAD original y de redistribución de la conversión antes de publicar datos o UF2 |

La cadena revisada es Chocolate Doom → RP2040 DOOM → PicoPlus. El fork mantiene `README-chocolate.md` y `README.RP2040.md` como referencias históricas. Ver [diferencias y decisión](03_FEASIBILITY.md).

- [ThumbyDOOM de austinio7116, 22070a1](https://github.com/austinio7116/ThumbyDOOM/tree/22070a1ef3e24cd3255fcaa29ef95c0f763516fa), 2026-05-01. Render nativo 128×128 y SPI GC9107. Distinto de la referencia Thumby de F0. GPL v2 en el motor vendorizado. No se localizó LICENSE en raíz para atribuir los términos de toda la capa propia.
- [Archivo del shareware de id Software](https://www.gamers.org/pub/idgames/idstuff/doom/). Para el experimento se usó `doom-1.8.wad.gz` y se convirtió localmente. SHA-256 del WAD descomprimido `bb449c7480e9a02a62012d041406e8e43daa51caa0650646d1307d8650b8f837`.
