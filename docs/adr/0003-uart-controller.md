# ADR-0003 — Mando UART para la primera prueba jugable

Fecha 2026-11-20. Decisión para el prototipo, pendiente de validación física.

Pico B usa UART0 TX en GP0 y Pico A usa UART0 RX en GP1, con tierra común y alimentación USB independiente. La TFT sigue en SPI0 GP17–GP21. UART permite probar con dos cables y una recepción acotada. Véase el [protocolo](../06_PROTOCOL.md).

USB HID requeriría un dispositivo USB en B, host en A, un enlace con VBUS y compatibilidad con TinyUSB y el port adaptado. El perfil ST7735 tiene el USB del motor desactivado. Faltan mediciones comparativas de latencia y SRAM. UART deja GP0 de A libre para TX hacia el servidor. Cualquier retorno de C deberá evitar GP1 mientras lo use B.

Se implementan W/A/S/D, FIRE, USE, WEAPON y MENU. El personaje corre por defecto. WEAPON reemplaza al botón RUN propuesto en ADR-0002 y selecciona el arma siguiente.
