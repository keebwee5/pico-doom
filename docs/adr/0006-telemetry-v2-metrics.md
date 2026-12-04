# ADR 0006 — Telemetría v2 con métricas de presentación y entrada del mando

**Fecha** · 2026-12-04. **Estado** · Proposed, pendiente de revisión del equipo y de prueba física. Amplía el formato de [ADR 0004](0004-uart-telemetry.md) sin cambiar el cableado, la velocidad ni la cadencia.

**Contexto** · El dashboard debe mostrar los FPS reales de GAME y los inputs del mando. La trama v1 de 18 bytes no tiene espacio para esos datos. Las tareas F4.3 (FPS) y F5.3 (visualizador de inputs) propusieron por separado dos formatos v2 incompatibles con el mismo número de versión. Se adoptó uno solo, el de F5.3, para cambiar la trama una única vez.

**Alternativas para el FPS** · (1) Calcular FPS en SERVER a partir de la secuencia. No sirve, porque la secuencia sigue la cadencia de telemetría y no la de la pantalla. (2) Contar tics de DOOM. Tampoco, porque los tics avanzan a 35 Hz aunque la pantalla se atrase. (3) Medir en GAME la salida real de la TFT y enviar el resultado. Es la opción elegida.

**Decisión** · Versión 2 de 26 bytes, tal como la define F5.3. Los bytes 17–20 llevan banderas, botones, máscara retenida y giro. Los bytes 21–24 llevan FPS × 10 y tiempo medio de cuadro en décimas de ms, con `0xFFFF` como no disponible. GAME mide en `doom_lcd_present()` con reloj monotónico de 64 bits sobre ventanas de al menos 1 s y satura los valores medidos en `0xFFFE`. SERVER acepta v1 y v2 por longitud según la versión.

**Consecuencias** · La trama cabe en la FIFO TX de 32 bytes y el envío sigue sin bloquear. El enlace usa ≈2.3 ms cada 250 ms. Un SERVER v1 descarta tramas v2, así que SERVER se actualiza primero. El CRC-8 conserva su baja probabilidad de aceptar ruido. El dato inválido dura hasta la siguiente trama.

**Evidencia** · [F4.3](../tasks/F4.3.md), [F5.3](../tasks/F5.3.md), [T-404](../tests/RESULTS.md#t-404--fps-y-métricas-en-el-servidor-f43) y [protocolo](../06_PROTOCOL.md).
