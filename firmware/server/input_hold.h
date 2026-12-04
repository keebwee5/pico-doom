#ifndef DOOM_SERVER_INPUT_HOLD_H
#define DOOM_SERVER_INPUT_HOLD_H

#include "../telemetry/link.h"

/*
 * Keeps each button visible for INPUT_HOLD_MS after the last snapshot that
 * reported it, so a short press survives the browser polling interval (1 s plus request
 * time). tests/input_tap_visibility_sim.py justifies 1.5 s over 1 s.
 * The hold is time based, so several open browsers see the same result.
 */
enum { INPUT_HOLD_MS = 1500, INPUT_HOLD_BUTTONS = 8 };

typedef struct {
    uint32_t last_seen[INPUT_HOLD_BUTTONS];
    uint8_t seen;
} input_hold_t;

static inline void input_hold_reset(input_hold_t *hold)
{
    *hold = (input_hold_t){0};
}

/* Call once per valid snapshot. Offline or v1 snapshots clear the hold. */
static inline void input_hold_update(input_hold_t *hold, const telemetry_state_t *state,
                                     uint32_t now)
{
    if (state->version < TELEMETRY_VERSION || !state->controller_connected) {
        input_hold_reset(hold);
        return;
    }
    uint8_t pressed = (uint8_t)(state->buttons | state->buttons_latched);
    for (unsigned i = 0; i < INPUT_HOLD_BUTTONS; ++i) {
        if (pressed & (1u << i)) {
            hold->last_seen[i] = now;
            hold->seen |= (uint8_t)(1u << i);
        }
    }
}

static inline uint8_t input_hold_recent(const input_hold_t *hold, uint32_t now)
{
    uint8_t mask = 0;
    for (unsigned i = 0; i < INPUT_HOLD_BUTTONS; ++i) {
        if ((hold->seen & (1u << i)) && now - hold->last_seen[i] < INPUT_HOLD_MS)
            mask |= (uint8_t)(1u << i);
    }
    return mask;
}
#endif
