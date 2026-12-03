#ifndef CONTROLLER_LINK_H
#define CONTROLLER_LINK_H

#include <stdbool.h>
#include <stdint.h>

enum {
    CONTROLLER_TX_GPIO = 0, GAME_RX_GPIO = 1,
    CONTROLLER_BAUD = 115200, CONTROLLER_PERIOD_MS = 10,
    CONTROLLER_TIMEOUT_MS = 120, CONTROLLER_SYNC = 0xa5,
    CONTROLLER_AXIS_BIAS = 128, CONTROLLER_AXIS_MAX = 100,
    CONTROLLER_FRAME_SIZE = 4
};

typedef enum {
    BUTTON_W, BUTTON_A, BUTTON_S, BUTTON_D, BUTTON_FIRE, BUTTON_USE,
    BUTTON_WEAPON, BUTTON_MENU, BUTTON_COUNT
} controller_button_t;

typedef struct {
    uint32_t window;
    unsigned count;
} controller_parser_t;

typedef struct {
    uint8_t buttons;
    int turn;
} controller_state_t;

static inline uint8_t controller_crc(uint8_t buttons, uint8_t axis)
{
    uint8_t crc = 0;
    const uint8_t payload[] = { buttons, axis };
    for (unsigned i = 0; i < sizeof(payload); ++i) {
        crc ^= payload[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (uint8_t)((crc << 1) ^ ((crc & 0x80) ? 0x07 : 0));
    }
    return crc;
}

static inline bool controller_parse(controller_parser_t *parser, uint8_t byte,
                                    controller_state_t *state)
{
    parser->window = (parser->window << 8) | byte;
    if (parser->count < CONTROLLER_FRAME_SIZE)
        ++parser->count;

    uint8_t buttons = (uint8_t)(parser->window >> 16);
    uint8_t axis = (uint8_t)(parser->window >> 8);
    int turn = (int)axis - CONTROLLER_AXIS_BIAS;
    if (parser->count != CONTROLLER_FRAME_SIZE ||
        (parser->window >> 24) != CONTROLLER_SYNC ||
        turn < -CONTROLLER_AXIS_MAX || turn > CONTROLLER_AXIS_MAX ||
        byte != controller_crc(buttons, axis))
        return false;

    *state = (controller_state_t){ buttons, turn };
    parser->count = 0;
    return true;
}
#endif
