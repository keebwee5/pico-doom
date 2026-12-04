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

UART0 de GAME GP0 a SERVER GP1, 115200 8N1. Cada 250 ms aproximadamente, GAME intenta enviar un snapshot al avanzar el motor. Si el transmisor está ocupado, difiere el envío sin esperar. La trama v2 mide 26 bytes y cabe completa en la FIFO TX de 32 bytes del PL011, lo que comprueba un `_Static_assert` en `minimal_io.c`. SERVER conserva la última trama válida en RAM. Marca el enlace caído tras 1500 ms sin una trama válida y recupera sincronía buscando el próximo encabezado. El enlace es unidireccional y no envía comandos.

### Versión 2 (actual)

| Bytes | Contenido |
| --- | --- |
| 0–1 | Sincronía `0xD6` y versión `2` |
| 2–4 | Secuencia módulo 256, episodio y mapa |
| 5–16 | Vida, armadura, bajas, objetos, secretos y segundos del nivel, en ese orden, enteros sin signo de 16 bits little-endian |
| 17 | Banderas. Bit 0: mando conectado según GAME. Los bits 1–7 se envían en 0 y se ignoran al recibir |
| 18 | Máscara de botones que GAME tiene validada al tomar el snapshot, en el orden de `controller_link.h` |
| 19 | Máscara retenida: OR de todas las tramas válidas del mando desde el snapshot anterior |
| 20 | Giro horizontal de −100 a +100 con sesgo +128 |
| 21–22 | FPS × 10, `u16` LE. `0xFFFF` = medición no disponible |
| 23–24 | Tiempo de cuadro en ms × 10, `u16` LE. `0xFFFF` = medición no disponible |
| 25 | CRC-8 de bytes 1–24, mismo polinomio |

Con el bit 0 de banderas en 0, GAME envía los bytes 18–19 en 0 y el byte 20 en 128. El estado del mando reutiliza el timeout de 120 ms de GAME: al vencer, el snapshot siguiente lo reporta desconectado y sin botones. Los bytes 21–24 quedan reservados para la métrica de rendimiento (tarea FPS). Mientras no exista una medición fiable, GAME envía `0xFFFF`.

### Compatibilidad con la versión 1

SERVER acepta tramas v1 de 18 bytes (bytes 0–16 iguales a v2 y CRC en el byte 17) y v2 en el mismo flujo. La longitud se deduce del byte de versión; una versión desconocida se descarta y el parser busca la siguiente sincronía. Una trama v1 no trae datos del mando ni de rendimiento, así que `/api/status` omite esos campos. GAME solo emite v2. Actualizar SERVER antes o junto con GAME; un SERVER antiguo descarta las tramas v2 y reporta `GAME sin señal UART`.

Mapa 0 identifica espera fuera de un nivel de usuario, incluida la demo automática y la intermisión. Los contadores vienen del jugador local, con saturación al rango de la trama. Los segundos son tics de nivel entre 35, con truncamiento.

## Score local por nivel

```text
score = 100 * kills + 250 * secrets + 20 * items - 2 * elapsed_seconds
```

La puntuación académica es un indicador en vivo por nivel. Puede ser negativa. Sigue los contadores que reinicia el motor al cargar nivel y se oculta fuera de un nivel de usuario o al vencer el enlace. La métrica vive en RAM durante la sesión.

## HTTP local del servidor

SERVER sirve `/`, `/input-overlay.js` y `/api/status` por HTTP local. El JSON siempre incluye `connected` y `active`. Con partida activa incluye `episode`, `map`, `health`, `armor`, `kills`, `items`, `secrets`, `seconds`, `score` y `sequence`. El navegador solicita una actualización un segundo después de terminar cada consulta y sustituye por un guion los valores de partida al volver al menú o perder la conexión. C mantiene el diagnóstico por USB CDC si Wi-Fi está desconfigurado o se cae. La red y la compilación se configuran en el [runbook de SERVER](../firmware/server/README.md#dashboard-wi-fi-local).

Con el enlace UART activo y una trama v2, el JSON incluye además los campos del mando, también fuera de partida (menú, demo):

| Campo | Significado |
| --- | --- |
| `controller_connected` | `true` si GAME recibe tramas válidas del mando |
| `buttons` | Máscara actual, bits 0–7 = W, A, S, D, FIRE, USE, WEAPON, MENU |
| `buttons_recent` | Botones vistos en los últimos 1500 ms, incluidos toques más cortos que un snapshot |
| `turn` | Giro de −100 a +100 |

Con el mando desconectado, `buttons`, `buttons_recent` y `turn` valen 0. Sin enlace UART o con GAME v1, los cuatro campos se omiten. Así el navegador distingue mando desconectado (`controller_connected:false`), GAME sin señal (`connected:false`) y fallo HTTP (la consulta falla).

La retención de 1500 ms vive en SERVER (`firmware/server/input_hold.h`) y depende del tiempo, no del cliente, así que varios navegadores ven lo mismo. El modelo `tests/input_tap_visibility_sim.py` estima que sin retención un toque de 100 ms se ve en ≈10 % de los casos con la cadencia de 250 ms por UART y 1 s de consulta, y con retención de 1500 ms en todos los casos simulados. Es una estimación de host, no una medición física.
