# Backlog — tareas secuenciales y puertas de aceptación

> Cambiar estado solo con evidencia en `tests/RESULTS.md`.

| ID | Fase | Responsable | Entregable verificable | Estado |
| --- | --- | --- | --- | --- |
| F0.1 | Auditoría fuentes/licencias | Equipo | Comparación de ports, commits, dependencias | Auditoría registrada |
| F0.2 | Entorno/build base | Equipo | Log y comando reproducible o bloqueo | Bloqueo baseline registrado |
| F0.3 | Redacción revisión F0 | Equipo | Informe + ADR elección | TODO |
| F1.1 | Driver ST7735 | Equipo | `firmware/game` demo RGB/test pattern | BUILD-PASS |
| F1.2 | Hardware pantalla | Usuario | Foto/video, offsets, medición SPI | Patrón reportado, evidencia pendiente |
| F1.3 | Documento display | Equipo | Resultados reproducibles y explicación | TODO |
| F2.1 | Spike pipeline gráficos | Equipo | Hook/adapter documentado | BUILD-PASS / HOST-TEST-PASS |
| F2.2 | DOOM en pantalla | Equipo + operador | Demo real, memoria, FPS | Arranque reportado, mediciones pendientes |
| F3.1 | Decisión enlace mando | Equipo | ADR USB HID/UART | ADR 0003 |
| F3.2 | Firmware mando | Equipo + operador | 8 botones + ADC, pruebas | BUILD-PASS / HOST-TEST-PASS, mando reportado |
| F4.1 | UART telemetría | Equipo + operador | Parser y serie de pruebas | BUILD-PASS / HOST-TEST-PASS |
| F4.2 | HTTP/dashboard/score | Equipo + operador | Web local con métricas reales | BUILD-PASS / HOST-TEST-PASS |
| F4.3 | FPS y métricas en el servidor | Angel + operador | FPS de la TFT en `/api/status` comparado con conteo físico | BUILD-PASS / HOST-TEST-PASS |
| F5.3 | Visualizador de inputs | Diego Navarro | Botones y giro del mando en el dashboard | BUILD-PASS / HOST-TEST-PASS, NOT-RUN-HW |
| F5.1 | Integración | Equipo | Demo completa y fallos conocidos | TODO |
| F5.2 | Presentación | Equipo | Guion, diapositivas/argumentos | TODO |

Orden recomendado: F0 → F1 → F2 → F3 → F4 → F5. Se permite desarrollar tests/protocolos paralelos en ramas separadas sin afirmar que el hardware funciona.
