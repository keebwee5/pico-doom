#ifndef DOOM_TELEMETRY_LINK_H
#define DOOM_TELEMETRY_LINK_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum {
    TELEMETRY_TX_GPIO = 0, TELEMETRY_RX_GPIO = 1, TELEMETRY_BAUD = 115200,
    TELEMETRY_PERIOD_MS = 250, TELEMETRY_TIMEOUT_MS = 1500,
    TELEMETRY_SYNC = 0xd6, TELEMETRY_VERSION = 1, TELEMETRY_SIZE = 18
};

typedef struct {
    uint8_t sequence, episode, map;
    uint16_t health, armor, kills, items, secrets, seconds;
} telemetry_state_t;

typedef struct {
    uint8_t bytes[TELEMETRY_SIZE];
    unsigned count;
} telemetry_parser_t;

static inline uint8_t telemetry_crc(const uint8_t *bytes)
{
    uint8_t crc = 0;
    for (unsigned i = 1; i < TELEMETRY_SIZE - 1; ++i) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (uint8_t)((crc << 1) ^ ((crc & 0x80) ? 0x07 : 0));
    }
    return crc;
}

static inline void telemetry_encode(uint8_t *bytes, const telemetry_state_t *state)
{
    bytes[0] = TELEMETRY_SYNC;
    bytes[1] = TELEMETRY_VERSION;
    bytes[2] = state->sequence;
    bytes[3] = state->episode;
    bytes[4] = state->map;
    const uint16_t values[] = {
        state->health, state->armor, state->kills, state->items, state->secrets, state->seconds
    };
    for (unsigned i = 0; i < sizeof(values) / sizeof(values[0]); ++i) {
        bytes[5 + 2 * i] = (uint8_t)values[i];
        bytes[6 + 2 * i] = (uint8_t)(values[i] >> 8);
    }
    bytes[TELEMETRY_SIZE - 1] = telemetry_crc(bytes);
}

static inline uint16_t telemetry_read_u16(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] | (uint16_t)bytes[1] << 8);
}

static inline bool telemetry_parse(telemetry_parser_t *parser, uint8_t byte,
                                   telemetry_state_t *state)
{
    uint8_t *bytes = parser->bytes;
    if (parser->count == 0 && byte != TELEMETRY_SYNC)
        return false;
    bytes[parser->count++] = byte;
    if (parser->count < TELEMETRY_SIZE)
        return false;

    if (bytes[1] != TELEMETRY_VERSION || byte != telemetry_crc(bytes)) {
        unsigned start = 1;
        while (start < TELEMETRY_SIZE && bytes[start] != TELEMETRY_SYNC)
            ++start;
        parser->count = TELEMETRY_SIZE - start;
        memmove(bytes, bytes + start, parser->count);
        return false;
    }
    *state = (telemetry_state_t){
        .sequence = bytes[2], .episode = bytes[3], .map = bytes[4],
        .health = telemetry_read_u16(bytes + 5), .armor = telemetry_read_u16(bytes + 7),
        .kills = telemetry_read_u16(bytes + 9), .items = telemetry_read_u16(bytes + 11),
        .secrets = telemetry_read_u16(bytes + 13), .seconds = telemetry_read_u16(bytes + 15)
    };
    parser->count = 0;
    return true;
}

static inline int32_t telemetry_score(const telemetry_state_t *state)
{
    return 100L * state->kills + 250L * state->secrets +
           20L * state->items - 2L * state->seconds;
}
#endif
