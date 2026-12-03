# pico-doom

Consola de DOOM shareware sobre **tres Raspberry Pi Pico 2 W**: GAME (juego y TFT ST7735), CONTROLLER (ocho botones y potenciómetro) y SERVER (UART y dashboard Wi-Fi local).

## Para empezar

```bash
git clone --recurse-submodules git@github.com:keebwee5/pico-doom.git
cd pico-doom
bash scripts/doctor.sh
```

Consulta las [instrucciones de compilación](docs/05_RUNBOOK.md) y verifica el [pinout y la alimentación](docs/02_HARDWARE.md) antes de conectar las placas. Los archivos fuente de CMake y las pruebas reproducibles se versionan. Los directorios de compilación, los binarios, los datos de juego y las credenciales se conservan localmente.

## Progreso

La fuente de verdad del estado y las pruebas es [`docs/INDEX.md`](docs/INDEX.md). El plan de fases vive en [`docs/04_BACKLOG.md`](docs/04_BACKLOG.md). Un `BUILD-PASS` **no** acredita funcionamiento físico.

## Organización

- `firmware/game/`: integración juego/display/telemetría.
- `firmware/controller/`: botones, ADC y enlace con game.
- `firmware/server/`: UART, puntuaciones, dashboard local.
- `third_party/`: fuentes upstream como submódulos (no modificarlas sin ADR).
- `tests/`: pruebas para módulos y protocolos.
- `scripts/`: utilidades seguras/reproducibles.
- `docs/`: bitácora, arquitectura, pinout, ADR, riesgos, resultados y guion.

## Créditos

Angel Rugerio · Axel García · Diego Navarro · Yohualli Luna. Las licencias de terceros deben conservarse y comprobarse antes de incorporar código o datos externos.
