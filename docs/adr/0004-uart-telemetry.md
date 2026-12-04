# ADR 0004 — Telemetría UART de GAME a SERVER

**Decisión** · Reusar el UART0 de GAME a 115200 8N1, con GP0 como TX y GP1 como RX del mando. SERVER usa solo GP1 como RX. Se evita ocupar un segundo periférico y el enlace conserva direcciones independientes.

**Formato** · Tramas binarias fijas con versión, secuencia y CRC-8. Usan 18 bytes por snapshot, sin codificación variable ni memoria dinámica en GAME. La pérdida de una trama se recupera con el siguiente estado y el timeout permite distinguir caída del enlace de la espera de partida.

**Score** · Se conserva la fórmula académica con valores negativos y alcance por nivel. El menú previo al juego, la demo automática y la intermisión se representan sin partida activa. No se guardan resultados ni se responde por UART.

**Evidencia** · [F4.1](../tasks/F4.1.md). El significado exacto de los campos se registra en [protocolo](../06_PROTOCOL.md).

**Actualización** · El formato vigente es la versión 2 de [ADR 0006](0006-telemetry-v2-metrics.md). SERVER sigue aceptando la trama de 18 bytes.
