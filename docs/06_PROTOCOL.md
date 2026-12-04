# Enlaces y telemetría (diseño preliminar)

## Controller → Game

El [prototipo UART](adr/0003-uart-controller.md) transmite de GP0 de B a GP1 de A, a 115200 baudios y 8N1. Usa tramas de cuatro bytes cada 10 ms:

| Byte | Significado |
| --- | --- |
| 0 | Sincronía `0xA5` |
| 1 | Máscara de botones. Bits 0 a 7 para W, A, S, D, FIRE, USE, WEAPON, MENU |
| 2 | Giro horizontal de −100 a +100, con sesgo +128 |
| 3 | CRC-8 de bytes 1 y 2, polinomio `0x07`, inicio `0x00`, sin reflexión ni XOR final |

B filtra el ADC, calibra el centro al encender y aplica 8 ms de antirrebote. A usa el último estado válido de cada sondeo, deriva pulsaciones y liberaciones y neutraliza el mando al vencer 120 ms sin trama válida. Una ventana deslizante recupera sincronía después de perder bytes. Las pulsaciones completas entre sondeos pueden perderse. El timeout se aplica en el siguiente sondeo del motor.

## Game → Server UART

UART0 de GAME GP0 a SERVER GP1, 115200 8N1. Cada 250 ms aproximadamente, GAME intenta enviar un snapshot de 18 bytes al avanzar el motor. Si el transmisor está ocupado, difiere el envío sin esperar. SERVER conserva la última trama válida en RAM. Marca el enlace caído tras 1500 ms sin una trama válida y recupera sincronía buscando el próximo encabezado. El enlace es unidireccional y no envía comandos.

| Bytes | Contenido |
| --- | --- |
| 0–1 | Sincronía `0xD6` y versión `1` |
| 2–4 | Secuencia módulo 256, episodio y mapa |
| 5–16 | Vida, armadura, bajas, objetos, secretos y segundos del nivel, en ese orden, enteros sin signo de 16 bits little-endian |
| 17 | CRC-8 de bytes 1–16, polinomio `0x07`, inicio `0x00`, sin reflexión ni XOR final |

Mapa 0 identifica espera fuera de un nivel de usuario, incluida la demo automática y la intermisión. Los contadores vienen del jugador local, con saturación al rango de la trama. Los segundos son tics de nivel entre 35, con truncamiento.

## Score local por nivel

```text
score = 100 * kills + 250 * secrets + 20 * items - 2 * elapsed_seconds
```

La puntuación académica es un indicador en vivo por nivel. Puede ser negativa. Sigue los contadores que reinicia el motor al cargar nivel y se oculta fuera de un nivel de usuario o al vencer el enlace. La métrica vive en RAM durante la sesión.

## HTTP local del servidor

SERVER sirve `/` y `/api/status` por HTTP local. El JSON siempre incluye `connected` y `active`. Con partida activa incluye `episode`, `map`, `health`, `armor`, `kills`, `items`, `secrets`, `seconds`, `score` y `sequence`. El navegador solicita una actualización un segundo después de terminar cada consulta y sustituye por un guion los valores de partida al volver al menú o perder la conexión. C mantiene el diagnóstico por USB CDC si Wi-Fi está desconfigurado o se cae. La red y la compilación se configuran en el [runbook de SERVER](../firmware/server/README.md#dashboard-wi-fi-local).
