# ADR 0005 — Dashboard Wi-Fi en red local existente

**Decisión** · Pico C opera como estación Wi-Fi de 2.4 GHz con IPv4 por DHCP. Sirve HTTP con lwIP en modo polling en el mismo ciclo que atiende UART. La URL se anuncia por USB CDC cuando la red le asigna IP. Un header C externo configura las credenciales de cada montaje.

**Alternativa considerada** · Punto de acceso propio. Una red existente evita que C deba provisionar un AP o atender DHCP como servidor. Para el montaje hace falta un router o hotspot con comunicación entre clientes. Si no hay red, el enlace UART y el diagnóstico USB siguen disponibles.

**Alcance** · Lectura local de métricas de la sesión, sin dependencia de internet. El firmware de red configurado se guarda localmente porque incluye credenciales.
