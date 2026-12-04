# Bitácora técnica

> Conservar las pruebas fallidas y registrar avances en las fichas de tarea y los resultados de prueba.

## 2026-11-19 — Preparación del proyecto (plantilla)
- **Objetivo:** organizar un proyecto de tres Pico 2 W, ST7735 SPI, control físico y servidor de telemetría.
- **Decisión:** iniciar F0 con auditoría de port antes de implementar display+DOOM.
- **Evidencia real:** ninguna prueba física aportada al crear esta plantilla.
- **Pendientes:** hardware revisado, versión exacta de módulo, evaluación de build, estrategia HDMI→SPI.

### Plantilla para nuevas entradas

```text
## AAAA-MM-DD HH:MM — Título [AGENTE]
- Fase / commit:
- Hipótesis u objetivo:
- Cambios:
- Comandos / pruebas:
- Resultado OBSERVADO:
- Nivel de evidencia:
- Problemas y causa probable:
- Decisión (si aplica, ADR):
- Explicación para exponer:
- Siguiente paso:
```

## 2026-11-27 — Checkpoint del mando y preparación de Pico C

Se conservaron los reportes del operador sobre TFT, arranque y mando. Se implementaron la telemetría del motor, el score local y el dashboard de C. Las ramas se separaron por tarea desde el checkpoint del mando. Los resultados verificables y las pruebas físicas aún pendientes se registran en [T-401 y T-402](tests/RESULTS.md#t-401--telemetría-de-nivel-y-score-f41).

## 2026-12-04 — Visualizador de inputs (F5.3)

Telemetría v2 con banderas, botones, máscara retenida, giro y dos campos reservados para FPS. GAME publica el estado del mando que ya valida y reutiliza su timeout. SERVER acepta v1 y v2, retiene botones 1500 ms y sirve un componente separado en `/input-overlay.js`. Builds de GAME y SERVER y pruebas host en [T-403](tests/RESULTS.md#t-403--visualizador-de-inputs-y-telemetría-v2-f53). Falta la prueba en placa.
