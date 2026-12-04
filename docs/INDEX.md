# Índice y estado del proyecto

**Estado global** · Firmware de las tres Pico compilado. Imagen y mando reportados por el operador. Pendiente la validación física de la Pico C y del conjunto completo.

**Foco actual** · F4, conectar y probar la Pico C. [Instrucciones de SERVER](../firmware/server/README.md).

**Actualización** · 2026-12-04.

## Documentos de referencia

| Documento | Para qué sirve |
| --- | --- |
| [Objetivo y alcance](00_PROJECT_BRIEF.md) | Qué se promete y qué no |
| [Arquitectura](01_ARCHITECTURE.md) | Tres Picos y flujos de datos |
| [Hardware y pinout](02_HARDWARE.md) | Conexiones propuestas y precauciones |
| [Factibilidad](03_FEASIBILITY.md) | Pruebas, hipótesis y elección del motor |
| [Backlog](04_BACKLOG.md) | Fases, gates y responsables |
| [Compilar/probar](05_RUNBOOK.md) | Procedimientos reproducibles |
| [Protocolo de telemetría](06_PROTOCOL.md) | Mensajes, invariantes, score |
| [Riesgos](RISKS.md) | Qué puede fallar |
| [Bitácora](LOGBOOK.md) | Qué se hizo y cuándo |
| [Flujo de trabajo](TEAM_WORKFLOW.md) | Equipo, ramas, PR y normas anticolisión |
| [Fichas por tarea](tasks/README.md) | Checkpoints y estado de cada tarea |
| [Aprendizajes](LEARNING.md) | Conceptos para entender y defender |
| [Pruebas](tests/RESULTS.md) | Evidencia observada |
| [Explicación y demo](PRESENTATION.md) | Guion para exponer |
| [Referencias](REFERENCES.md) | Origen de bibliotecas y especificaciones |
| [Decisiones](adr/README.md) | ADRs técnicos |

## Tablero de estado (actualizar al finalizar cada tarea)

| Fase | Estado | Evidencia | Próxima acción |
| --- | --- | --- | --- |
| F0 Factibilidad | CONDITIONAL | Auditoría y port alternativo compilado en F2 | Cerrar pendientes de trazabilidad |
| F1 ST7735 | BUILD-PASS | Patrón visible reportado | Registrar foto y medición SPI |
| F2 DOOM+video | BUILD-PASS | Arranque reportado y flash verificada en host | Registrar video y mediciones |
| F3 Controlador | BUILD-PASS / HOST-TEST-PASS | Mando operativo reportado | Registrar acciones, latencia y pérdida de enlace |
| F4 Servidor | BUILD-PASS / HOST-TEST-PASS | T-401 a T-404 (telemetría v2, inputs y FPS). Sin prueba física | Cablear y probar UART, Wi-Fi, score y FPS |
| F5 Integración/demo | PROPOSED | Sin pruebas | Pruebas end-to-end |

**Regla:** cada dato marcado `PASS-HW` debe tener evidencia real identificable en `tests/RESULTS.md`.
