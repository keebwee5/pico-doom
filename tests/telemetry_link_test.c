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
    return 0;
}
