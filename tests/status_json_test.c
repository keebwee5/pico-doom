#include "../firmware/server/status_json.h"

#include <assert.h>
#include <string.h>

static const char *metrics(const telemetry_state_t *state, bool connected)
{
    static char text[STATUS_JSON_METRICS_MAX];
    int len = status_json_metrics(text, sizeof(text), state, connected);
    assert(len >= 0 && (size_t)len == strlen(text));
    return text;
}

int main(void)
{
    const uint16_t none = TELEMETRY_METRIC_UNAVAILABLE;

    // Measured values are decimal numbers with one fractional digit.
    assert(strcmp(metrics(&(telemetry_state_t){ .fps_x10 = 173, .frame_ms_x10 = 578 }, true),
                  ",\"fps\":17.3,\"frame_ms\":57.8") == 0);
    assert(strcmp(metrics(&(telemetry_state_t){ .fps_x10 = 0, .frame_ms_x10 = 1 }, true),
                  ",\"fps\":0.0,\"frame_ms\":0.1") == 0);

    // Unavailable (no fresh window, or a version 1 GAME) is null, never a number.
    assert(strcmp(metrics(&(telemetry_state_t){ .fps_x10 = none, .frame_ms_x10 = none }, true),
                  ",\"fps\":null,\"frame_ms\":null") == 0);
    uint8_t v1[TELEMETRY_SIZE_V1] = { TELEMETRY_SYNC, TELEMETRY_VERSION_V1, 0, 1, 1 };
    v1[TELEMETRY_SIZE_V1 - 1] = telemetry_crc_n(v1, TELEMETRY_SIZE_V1);
    telemetry_parser_t parser = {0};
    telemetry_state_t old = {0};
    bool received = false;
    for (unsigned i = 0; i < sizeof(v1); ++i)
        received |= telemetry_parse(&parser, v1[i], &old);
    assert(received);
    assert(strcmp(metrics(&old, true), ",\"fps\":null,\"frame_ms\":null") == 0);

    // Expired link: values still in memory are withheld.
    assert(strcmp(metrics(&(telemetry_state_t){ .fps_x10 = 173, .frame_ms_x10 = 578 }, false),
                  ",\"fps\":null,\"frame_ms\":null") == 0);

    // Widest output fits STATUS_JSON_METRICS_MAX, the buffer the dashboard uses.
    const char *widest = metrics(&(telemetry_state_t){ .fps_x10 = 0xfffe,
                                                        .frame_ms_x10 = 0xfffe }, true);
    assert(strcmp(widest, ",\"fps\":6553.4,\"frame_ms\":6553.4") == 0);
    assert(strlen(widest) < STATUS_JSON_METRICS_MAX);

    // Too small a buffer fails instead of truncating JSON.
    char tiny[8];
    assert(status_json_metrics(tiny, sizeof(tiny),
                               &(telemetry_state_t){ .fps_x10 = 1 }, true) < 0);
    return 0;
}
