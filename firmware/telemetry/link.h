#ifndef DOOM_TELEMETRY_LINK_H
#define DOOM_TELEMETRY_LINK_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/*
 * Game -> Server snapshot. GAME always sends version 2. SERVER accepts
 * version 1 (18 bytes, level data only) and version 2 (26 bytes, level data
 * plus controller and performance fields). See docs/06_PROTOCOL.md.
 */
enum {
    TELEMETRY_TX_GPIO = 0, TELEMETRY_RX_GPIO = 1, TELEMETRY_BAUD = 115200,
    TELEMETRY_PERIOD_MS = 250, TELEMETRY_TIMEOUT_MS = 1500,
    TELEMETRY_SYNC = 0xd6,
    TELEMETRY_VERSION_V1 = 1, TELEMETRY_SIZE_V1 = 18,
    TELEMETRY_VERSION = 2, TELEMETRY_SIZE = 26,
    TELEMETRY_MAX_SIZE = TELEMETRY_SIZE,
    TELEMETRY_INPUT_BIAS = 128,
    /* Value sent while a performance measurement is not available. */
    TELEMETRY_METRIC_UNAVAILABLE = 0xffff
};

/* Bits of the v2 flags byte. Undefined bits are sent as 0 and ignored. */
enum { TELEMETRY_FLAG_CONTROLLER = 1u << 0 };

typedef struct {
    uint8_t version;
    uint8_t sequence, episode, map;
    uint16_t health, armor, kills, items, secrets, seconds;
    /* Version 2 only. Zero/unavailable when the frame is version 1. */
    bool controller_connected;
    uint8_t buttons;         /* Mask received by GAME at sampling time. */
    uint8_t buttons_latched; /* OR of every valid mask since the previous snapshot. */
    int8_t turn;             /* -100..+100, 0 while the controller is offline. */
    uint16_t fps_x10, frame_ms_x10;
} telemetry_state_t;

typedef struct {
    uint8_t bytes[TELEMETRY_MAX_SIZE];
    unsigned count;
} telemetry_parser_t;

static inline unsigned telemetry_size_for_version(uint8_t version)
{
    switch (version) {
        case TELEMETRY_VERSION_V1: return TELEMETRY_SIZE_V1;
        case TELEMETRY_VERSION: return TELEMETRY_SIZE;
        default: return 0;
    }
}

/* CRC-8 (poly 0x07, init 0) over bytes 1..size-2. */
static inline uint8_t telemetry_crc_n(const uint8_t *bytes, unsigned size)
{
    uint8_t crc = 0;
    for (unsigned i = 1; i < size - 1; ++i) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (uint8_t)((crc << 1) ^ ((crc & 0x80) ? 0x07 : 0));
    }
    return crc;
}

static inline uint8_t telemetry_crc(const uint8_t *bytes)
{
    return telemetry_crc_n(bytes, TELEMETRY_SIZE);
}

static inline void telemetry_write_u16(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
}

static inline uint16_t telemetry_read_u16(const uint8_t *bytes)
{
    return (uint16_t)(bytes[0] | (uint16_t)bytes[1] << 8);
}

static inline int8_t telemetry_clamp_turn(int turn)
{
    if (turn < -100)
        return -100;
    return (int8_t)(turn > 100 ? 100 : turn);
}

/* Encodes a version 2 frame of TELEMETRY_SIZE bytes. */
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
    for (unsigned i = 0; i < sizeof(values) / sizeof(values[0]); ++i)
        telemetry_write_u16(bytes + 5 + 2 * i, values[i]);
    bool online = state->controller_connected;
    bytes[17] = online ? TELEMETRY_FLAG_CONTROLLER : 0;
    bytes[18] = online ? state->buttons : 0;
    bytes[19] = online ? state->buttons_latched : 0;
    bytes[20] = (uint8_t)(TELEMETRY_INPUT_BIAS + (online ? telemetry_clamp_turn(state->turn) : 0));
    telemetry_write_u16(bytes + 21, state->fps_x10);
    telemetry_write_u16(bytes + 23, state->frame_ms_x10);
    bytes[TELEMETRY_SIZE - 1] = telemetry_crc(bytes);
}

static inline void telemetry_decode(const uint8_t *bytes, telemetry_state_t *state)
{
    *state = (telemetry_state_t){
        .version = bytes[1],
        .sequence = bytes[2], .episode = bytes[3], .map = bytes[4],
        .health = telemetry_read_u16(bytes + 5), .armor = telemetry_read_u16(bytes + 7),
        .kills = telemetry_read_u16(bytes + 9), .items = telemetry_read_u16(bytes + 11),
        .secrets = telemetry_read_u16(bytes + 13), .seconds = telemetry_read_u16(bytes + 15),
        .fps_x10 = TELEMETRY_METRIC_UNAVAILABLE, .frame_ms_x10 = TELEMETRY_METRIC_UNAVAILABLE
    };
    if (bytes[1] != TELEMETRY_VERSION)
        return;
    state->controller_connected = (bytes[17] & TELEMETRY_FLAG_CONTROLLER) != 0;
    if (state->controller_connected) {
        state->buttons = bytes[18];
        state->buttons_latched = (uint8_t)(bytes[19] | bytes[18]);
        state->turn = telemetry_clamp_turn((int)bytes[20] - TELEMETRY_INPUT_BIAS);
    }
    state->fps_x10 = telemetry_read_u16(bytes + 21);
    state->frame_ms_x10 = telemetry_read_u16(bytes + 23);
}

static inline void telemetry_drop_first(telemetry_parser_t *parser)
{
    --parser->count;
    memmove(parser->bytes, parser->bytes + 1, parser->count);
}

/*
 * Feeds one byte. Returns true when a complete valid frame of a known version
 * ends with this byte. On a bad version or CRC it discards the first byte and
 * searches the buffered bytes for the next sync, so a payload byte equal to
 * TELEMETRY_SYNC cannot lock the parser.
 */
static inline bool telemetry_parse(telemetry_parser_t *parser, uint8_t byte,
                                   telemetry_state_t *state)
{
    if (parser->count >= TELEMETRY_MAX_SIZE)
        parser->count = 0;
    parser->bytes[parser->count++] = byte;
    for (;;) {
        if (parser->count == 0)
            return false;
        if (parser->bytes[0] != TELEMETRY_SYNC) {
            telemetry_drop_first(parser);
            continue;
        }
        if (parser->count < 2)
            return false;
        unsigned size = telemetry_size_for_version(parser->bytes[1]);
        if (size == 0) {
            telemetry_drop_first(parser);
            continue;
        }
        if (parser->count < size)
            return false;
        if (parser->bytes[size - 1] != telemetry_crc_n(parser->bytes, size)) {
            telemetry_drop_first(parser);
            continue;
        }
        telemetry_decode(parser->bytes, state);
        parser->count -= size;
        memmove(parser->bytes, parser->bytes + size, parser->count);
        return true;
    }
}

static inline int32_t telemetry_score(const telemetry_state_t *state)
{
    return 100L * state->kills + 250L * state->secrets +
           20L * state->items - 2L * state->seconds;
}
#endif
