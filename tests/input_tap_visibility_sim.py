#!/usr/bin/env python3
"""Modelo host: probabilidad de que el navegador vea un toque breve del mando.

No es una medición física. Modela las cadencias documentadas:
- CONTROLLER envía una trama cada 10 ms.
- GAME sondea el mando una vez por tic (35 Hz) y envía telemetría cada 250 ms.
- El navegador consulta /api/status cada 1000 ms más el tiempo de la petición.

Compara la máscara instantánea con la máscara retenida (latch en GAME y
retención temporal en SERVER, INPUT_HOLD_MS).

    python3 tests/input_tap_visibility_sim.py
"""
import random

TIC_MS = 1000 / 35
FRAME_MS = 10
TELEMETRY_MS = 250
BROWSER_MS = 1000
RTT_MS = (20, 80)


def visible(duration, hold_ms, rng):
    """Devuelve (visto_sin_retención, visto_con_retención) para un toque."""
    start = rng.uniform(2000, 3000)
    end = start + duration
    frame_phase = rng.uniform(0, FRAME_MS)
    poll = rng.uniform(0, TIC_MS)
    last_sent = -1e9
    latched = False
    snapshots = []  # (instante de llegada, botón actual, botón retenido)
    while poll < 6000:
        first = int((poll - TIC_MS - frame_phase) // FRAME_MS) + 1
        frames = [frame_phase + k * FRAME_MS for k in range(first, first + 4)]
        frames = [f for f in frames if poll - TIC_MS < f <= poll]
        latched |= any(start <= f < end for f in frames)
        current = bool(frames) and start <= max(frames) < end
        if poll - last_sent >= TELEMETRY_MS:
            snapshots.append((poll + 3, current, latched))
            latched = False
            last_sent = poll
        poll += TIC_MS

    seen_now = seen_hold = False
    request = rng.uniform(0, BROWSER_MS)
    while request < 6000:
        prior = [s for s in snapshots if s[0] <= request]
        if prior:
            seen_now |= prior[-1][1]
            seen_hold |= any(s[2] and request - s[0] < hold_ms for s in prior)
        request += BROWSER_MS + rng.uniform(*RTT_MS)
    return seen_now, seen_hold


def main():
    rng = random.Random(7)
    trials = 2000
    print("toque   instantáneo   retención 1000 ms   retención 1500 ms")
    for duration in (30, 60, 100, 150, 250, 500):
        counts = [0, 0, 0]
        for _ in range(trials):
            now, hold_1000 = visible(duration, 1000, rng)
            _, hold_1500 = visible(duration, 1500, rng)
            counts[0] += now
            counts[1] += hold_1000
            counts[2] += hold_1500
        pct = [100 * c / trials for c in counts]
        print(f"{duration:4d} ms {pct[0]:9.1f} % {pct[1]:15.1f} % {pct[2]:17.1f} %")


if __name__ == "__main__":
    main()
