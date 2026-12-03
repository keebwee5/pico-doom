# Hardware y cableado — PROPUESTA, NO VALIDADO

## Elementos
- 3 × Raspberry Pi Pico 2 W (verificar unidades realmente disponibles).
- 1 × ST7735/ST7735S TFT 1.8", 128×160, SPI (pantalla azul ya comprada).
- 8 × pulsadores; 1 × joystick analógico de protoboard con resorte (perfil provisional, sustituye al potenciómetro ~10 kΩ); resistencias/cables/protoboard/alimentación.
- Adaptador/conectores para USB HID o cables UART según decisión del gate F3.
- Herramientas de soldadura para headers de la TFT si vinieron sin soldar.

## Pico A → TFT (propuesta SPI0, **no conectar sin verificar módulo**)

| TFT | Pico A | Observaciones |
| --- | --- | --- |
| GND | GND | Tierra común |
| VCC | 3V3(OUT) **solo si el módulo lo admite** | Verificar serigrafía/regulador; no asumir tolerancia |
| SCL / SCK | GP18 / SPI0 SCK | SPI clock |
| SDA / MOSI | GP19 / SPI0 TX | SPI transmit |
| CS | GP17 | Chip select |
| DC / A0 | GP20 | Datos/comando |
| RES / RST | GP21 | Reset |
| BL / LED | **POR DEFINIR** | Revisar si necesita resistor, PWM, transistor o alimentación particular |

**Atención:** algunas variantes ST7735 requieren offsets de filas/columnas, MADCTL diferente y orden RGB/BGR. La orientación se comprueba con patrones en hardware. La pantalla no tiene tacto. SPI no implica I²C aunque use etiqueta `SDA`.

## Pico B → controles (propuesta)

| Acción | GPIO propuesto | Método |
| --- | --- | --- |
| W / A / S / D | GP2 / GP3 / GP4 / GP5 | Entrada con pull-up, botón a GND |
| FIRE / USE | GP6 / GP7 | Igual |
| WEAPON / MENU | GP8 / GP9 | Igual |
| Joystick eje X (VRx) | GP26 / ADC0 | +V a 3V3(OUT), GND común; eje Y (VRy) y pulsador (SW) sin conectar |

**Perfil provisional del joystick.** Joystick analógico de dos potenciómetros con centrado por resorte, solo se usa el eje horizontal. Antes de conectar, verificar que el módulo funciona a 3.3 V y que VRx es la salida directa del potenciómetro, sin amplificador ni nivel de 5 V. **No alimentar el módulo con 5 V**: VRx llegaría a GP26 por encima de 3.3 V. Si el modelo confirmado por el equipo no es analógico (por ejemplo, salida digital o I²C), revisar pinout e interfaz antes de cablear.

El firmware calibra el centro promediando 128 lecturas al encender B, por lo que el joystick debe estar **suelto** al energizar. Un promedio fuera de 1024–3071 se descarta y se usa 2047. Luego aplica un filtro IIR de ¾, una zona muerta de ±160 cuentas y satura a ±100 a 64 cuentas de cada extremo del ADC. Si al mover a la derecha DOOM gira a la izquierda, recompilar con `-DJOYSTICK_INVERT_X=ON`.

## Pico A → Pico C, telemetría UART0

Con las placas apagadas, cablear estas dos conexiones y luego alimentar cada Pico por su propio USB.

| Pico A (GAME) | Pico C (SERVER) |
| --- | --- |
| GP0, pin físico **1**, TX | GP1, pin físico **2**, RX |
| GND, pin físico **3** o cualquier GND disponible | GND, pin físico **3** |

Conservar B GP0 → A GP1 y la tierra común de las tres placas. GAME usa TX y RX distintos del mismo UART0 a 115200 8N1. Dejar C GP0 libre. Los GPIO usan lógica de 3.3 V. Con alimentación USB individual, el enlace solo usa los cables de señal y GND.

## Validaciones obligatorias antes de energizar
1. Confirmar voltaje y distribución exacta de pines del módulo TFT por foto/datasheet.
2. Soldar headers, inspeccionar puentes de soldadura, revisar continuidad con multímetro si disponible.
3. Verificar GND común, alimentación del joystick a 3V3 y sentido del eje X.
4. Comprobar que los pines usados no chocan con una interfaz añadida.
5. Medir/demostrar que no llegan 5 V a GPIO.

## Conexiones para la versión mínima jugable

La TFT conserva SPI0 TX GP19, SCK GP18, CS GP17, DC GP20 y RST GP21. Falta identificar el módulo para confirmar VCC y BL. El firmware no usa un GPIO para BL.

Para el [prototipo del mando UART](adr/0003-uart-controller.md), cablear Pico B GP0 (pin físico 1) → Pico A GP1 (pin físico 2), y GND ↔ GND (pin físico 3 disponible en ambas). Alimentar por USB independiente. Los botones van entre GP2–GP9 y GND, en el orden de la tabla anterior. En el joystick, +V a 3V3(OUT) (pin físico 36) y GND de B, VRx a GP26 (pin físico 31); VRy y SW quedan sin conectar. Dejarlo suelto al energizar B. La configuración se compiló y queda por probar en hardware.
