#ifndef DOOM_SERVER_DASHBOARD_H
#define DOOM_SERVER_DASHBOARD_H

#include "../telemetry/link.h"

void dashboard_init(void);
void dashboard_poll(const telemetry_state_t *state, bool connected, uint32_t now);

#endif
