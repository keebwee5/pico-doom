# Tests

Tests host y fixtures: parsers, framing, input mapping, score y golden tests. Separar pruebas simuladas y físicas.

## Pruebas host

Desde la raíz del repositorio, cada prueba debe salir con código 0:

```bash
for t in controller_link_test telemetry_link_test frame_meter_test status_json_test input_hold_test; do
  cc -std=c11 -Wall -Wextra -Werror tests/$t.c -o /tmp/pico-$t && /tmp/pico-$t || echo "FALLÓ $t"
done
```

- `telemetry_link_test`: trama v2 y v1, campos del mando y de FPS, CRC, resincronización y score.
- `frame_meter_test`: FPS y tiempo de cuadro con intervalos sintéticos, caducidad y pausas.
- `status_json_test`: `fps` y `frame_ms` de `/api/status`, valores `null` y longitud máxima.
- `input_hold_test`: retención de botones en SERVER.

Las pruebas del overlay corren con `node tests/input_overlay_test.js` y `python3 tests/input_tap_visibility_sim.py`.
