#ifndef DOOM_SERVER_STATUS_JSON_H
#define DOOM_SERVER_STATUS_JSON_H

// Presentation metrics for GET /api/status. Kept free of lwIP and SDK calls so
// that host tests can check the formatting and the "unavailable" handling.

#include "../telemetry/link.h"

#include <stddef.h>
#include <stdio.h>

// Longest text of ",\"fps\":6553.4,\"frame_ms\":6553.4", checked by tests.
enum { STATUS_JSON_METRICS_MAX = 32 };

// Writes a tenths value as a decimal JSON number, or null when unavailable.
static inline int status_json_tenths(char *out, size_t capacity, uint16_t value)
{
    if (value == TELEMETRY_METRIC_UNAVAILABLE)
        return snprintf(out, capacity, "null");
    return snprintf(out, capacity, "%u.%u", value / 10u, value % 10u);
}

// Writes ,"fps":...,"frame_ms":... for the dashboard JSON. connected is the SERVER
// view of the UART link: when it is false both values are null, so an expired
// snapshot is never published. Version 1 frames decode as unavailable.
// Returns the length written, or a negative value when it would not fit.
static inline int status_json_metrics(char *out, size_t capacity,
                                      const telemetry_state_t *state, bool connected)
{
    char fps[8], frame_ms[8];
    status_json_tenths(fps, sizeof(fps),
                       connected ? state->fps_x10 : TELEMETRY_METRIC_UNAVAILABLE);
    status_json_tenths(frame_ms, sizeof(frame_ms),
                       connected ? state->frame_ms_x10 : TELEMETRY_METRIC_UNAVAILABLE);
    int len = snprintf(out, capacity, ",\"fps\":%s,\"frame_ms\":%s", fps, frame_ms);
    return len < 0 || (size_t)len >= capacity ? -1 : len;
}

#endif
