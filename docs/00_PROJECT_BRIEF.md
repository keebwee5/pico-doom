# Objetivo, alcance y criterios de éxito

## Objetivo
Diseñar e implementar una consola embebida capaz de ejecutar una versión autorizada de DOOM shareware en una Raspberry Pi Pico 2 W, con imagen en TFT ST7735, mando físico en una segunda Pico y servidor de métricas/score en una tercera Pico 2 W, con dashboard Wi-Fi.

## Equipo
Angel Rugerio · Axel García · Diego Navarro · Yohualli Luna.

## Alcance funcional
- GAME ejecuta motor y expone estado de la partida.
- CONTROLLER transmite 8 botones y eje analógico de giro.
- SERVER presenta telemetría y puntuación; exposición HTTP a un celular/laptop en la misma red local.
- Consola debe operar autónomamente **sin una PC ejecutando el motor**. Alimentación por USB puede existir y debe explicitarse.

## Criterios de aceptación (metas, NO resultados)
1. ST7735 muestra patrón y movimiento con rendimiento medido.
2. Game compila para Pico 2 W; después DOOM inicia en hardware real con imagen perceptible.
3. Botones/giro funcionan y menú, puertas y cambio de arma son accesibles.
4. SERVER recibe datos reales (no fingidos), muestra dashboard local, calcula score reproducible.
5. Se puede explicar cada conexión, módulo, prueba y limitación con pruebas verificables.

## Fuera de alcance de la primera demo
- DOOM comercial completo, audio de alta fidelidad, multiplayer, joystick USB comercial, gráficos de pantalla grande, cloud/backend, transmisión de video por Wi-Fi.

## Cambio de alcance que debe quedar explícito
La propuesta anterior contemplaba **HDMI/monitor externo**. Se reemplazó por **ST7735 SPI** por viabilidad de ensamblaje/costo. Verificar que esto cumple los requisitos de evaluación; no ocultar la diferencia.
