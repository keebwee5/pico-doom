#ifndef DOOM_SERVER_DASHBOARD_H
#define DOOM_SERVER_DASHBOARD_H

#include "../telemetry/link.h"

void dashboard_init(void);
/* buttons_recent: mask from input_hold_recent(), already 0 when offline. */
void dashboard_poll(const telemetry_state_t *state, bool connected, uint8_t buttons_recent,
                    uint32_t now);

#endif
