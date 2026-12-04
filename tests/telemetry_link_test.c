#include "../firmware/telemetry/link.h"

#include <assert.h>

static bool feed(telemetry_parser_t *parser, const uint8_t *bytes, unsigned count,
                 telemetry_state_t *state)
{
    bool received = false;
    for (unsigned i = 0; i < count; ++i)
        received |= telemetry_parse(parser, bytes[i], state);
    return received;
}

int main(void)
{
    const telemetry_state_t sent = {
        .sequence = 255, .episode = 1, .map = 2, .health = TELEMETRY_SYNC,
        .armor = 100, .kills = 300, .items = 2, .secrets = 1, .seconds = 30
    };
    telemetry_state_t received = {0};
    telemetry_parser_t parser = {0};
    uint8_t frame[TELEMETRY_SIZE];
    telemetry_encode(frame, &sent);
    assert(frame[9] == 44 && frame[10] == 1);
    assert(feed(&parser, frame, sizeof(frame), &received));
    assert(received.sequence == 255 && received.episode == 1 && received.map == 2);
    assert(received.health == TELEMETRY_SYNC && received.armor == 100);
    assert(received.kills == 300 && received.items == 2 && received.secrets == 1);
    assert(received.seconds == 30 && telemetry_score(&received) == 30230);
    assert(telemetry_score(&(telemetry_state_t){.seconds = 30}) == -60);

    frame[10] ^= 1;
    assert(!feed(&parser, frame, sizeof(frame), &received));
    frame[10] ^= 1;
    assert(feed(&parser, frame, sizeof(frame), &received));
    assert(!feed(&parser, frame, 4, &received));
    assert(feed(&parser, frame, sizeof(frame), &received));
    frame[1]++;
    frame[TELEMETRY_SIZE - 1] = telemetry_crc(frame);
    assert(!feed(&parser, frame, sizeof(frame), &received));
    telemetry_encode(frame, &(telemetry_state_t){0});
    assert(feed(&parser, frame, sizeof(frame), &received));
    assert(received.sequence == 0 && received.map == 0 && telemetry_score(&received) == 0);
    assert(received.version == TELEMETRY_VERSION && !received.controller_connected);

    // Version 2 controller fields: both turn extremes and the press latch.
    const telemetry_state_t pad = {
        .sequence = 7, .controller_connected = true, .buttons = 0x11,
        .buttons_latched = 0x80, .turn = -100,
        .fps_x10 = TELEMETRY_METRIC_UNAVAILABLE, .frame_ms_x10 = TELEMETRY_METRIC_UNAVAILABLE
    };
    telemetry_encode(frame, &pad);
    assert(frame[17] == TELEMETRY_FLAG_CONTROLLER && frame[20] == 28);
    assert(feed(&parser, frame, sizeof(frame), &received));
    assert(received.controller_connected && received.buttons == 0x11);
    assert(received.buttons_latched == 0x91 && received.turn == -100);
    assert(received.fps_x10 == TELEMETRY_METRIC_UNAVAILABLE);
    telemetry_encode(frame, &(telemetry_state_t){ .controller_connected = true, .turn = 120 });
    assert(feed(&parser, frame, sizeof(frame), &received) && received.turn == 100);

    // An offline controller never carries buttons or turn, whatever the caller left set.
    telemetry_encode(frame, &(telemetry_state_t){ .buttons = 0xff, .buttons_latched = 0xff,
                                                  .turn = 50 });
    assert(frame[18] == 0 && frame[19] == 0 && frame[20] == TELEMETRY_INPUT_BIAS);
    assert(feed(&parser, frame, sizeof(frame), &received));
    assert(!received.controller_connected && received.buttons == 0 && received.turn == 0);

    // A corrupted controller byte is rejected and the next frame still parses.
    telemetry_encode(frame, &pad);
    frame[18] ^= 0x04;
    assert(!feed(&parser, frame, sizeof(frame), &received));
    frame[18] ^= 0x04;
    assert(feed(&parser, frame, sizeof(frame), &received));

    // Version 1 frames from older GAME firmware are still accepted, without input data.
    uint8_t v1[TELEMETRY_SIZE_V1] = { TELEMETRY_SYNC, TELEMETRY_VERSION_V1, 3, 1, 1 };
    v1[5] = 100;
    v1[TELEMETRY_SIZE_V1 - 1] = telemetry_crc_n(v1, TELEMETRY_SIZE_V1);
    assert(feed(&parser, v1, sizeof(v1), &received));
    assert(received.version == TELEMETRY_VERSION_V1 && received.health == 100);
    assert(received.sequence == 3 && !received.controller_connected);
    assert(received.fps_x10 == TELEMETRY_METRIC_UNAVAILABLE);

    // Back-to-back v1 and v2 frames, with garbage before and between them.
    uint8_t stream[3 + TELEMETRY_SIZE_V1 + 2 + TELEMETRY_SIZE];
    unsigned n = 0;
    stream[n++] = TELEMETRY_SYNC;
    stream[n++] = 0x02;
    stream[n++] = 0x55;
    memcpy(stream + n, v1, sizeof(v1));
    n += sizeof(v1);
    stream[n++] = TELEMETRY_SYNC;
    stream[n++] = TELEMETRY_SYNC;
    telemetry_encode(stream + n, &pad);
    n += TELEMETRY_SIZE;
    parser = (telemetry_parser_t){0};
    unsigned frames = 0;
    for (unsigned i = 0; i < n; ++i)
        frames += telemetry_parse(&parser, stream[i], &received);
    assert(frames == 2 && received.version == TELEMETRY_VERSION && received.buttons == 0x11);

    // Presentation metrics: little-endian tenths in bytes 21-24, independent of the pad.
    const telemetry_state_t metrics = {
        .map = 1, .kills = 4, .fps_x10 = 173, .frame_ms_x10 = 578,
        .controller_connected = true, .buttons = 0x01
    };
    telemetry_encode(frame, &metrics);
    assert(frame[21] == 173 && frame[22] == 0 && frame[23] == 0x42 && frame[24] == 0x02);
    assert(feed(&parser, frame, sizeof(frame), &received));
    assert(received.fps_x10 == 173 && received.frame_ms_x10 == 578);
    assert(received.kills == 4 && received.buttons == 0x01);
    // Largest measured value and the unavailable marker stay distinct on the wire.
    telemetry_encode(frame, &(telemetry_state_t){ .fps_x10 = 0xfffe,
                                                  .frame_ms_x10 = TELEMETRY_METRIC_UNAVAILABLE });
    assert(feed(&parser, frame, sizeof(frame), &received));
    assert(received.fps_x10 == 0xfffe && received.frame_ms_x10 == TELEMETRY_METRIC_UNAVAILABLE);
    // A corrupted metric byte is rejected like any other payload byte.
    frame[22] ^= 0x10;
    assert(!feed(&parser, frame, sizeof(frame), &received));
    return 0;
}
