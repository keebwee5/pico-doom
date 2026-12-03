#include "../firmware/input/controller_link.h"

#include <assert.h>

static bool frame(controller_parser_t *parser, controller_state_t *state,
                  uint8_t buttons, uint8_t axis, uint8_t crc)
{
    assert(!controller_parse(parser, CONTROLLER_SYNC, state));
    assert(!controller_parse(parser, buttons, state));
    assert(!controller_parse(parser, axis, state));
    return controller_parse(parser, crc, state);
}

int main(void)
{
    controller_parser_t parser = {0};
    controller_state_t state = {0};
    assert(controller_crc(0x12, 0x34) == 0xf1);

    // A complete state with the sync byte also present in the payload.
    assert(frame(&parser, &state, 0xa5, 28, controller_crc(0xa5, 28)));
    assert(state.buttons == 0xa5 && state.turn == -100);

    // A bad checksum or an out-of-range axis must leave the last state intact.
    assert(!frame(&parser, &state, 0, 128, controller_crc(0, 128) ^ 1));
    assert(!frame(&parser, &state, 0, 229, controller_crc(0, 229)));
    assert(state.buttons == 0xa5 && state.turn == -100);

    // A missing byte followed by a valid frame permits recovery.
    assert(!controller_parse(&parser, CONTROLLER_SYNC, &state));
    assert(!controller_parse(&parser, 0xff, &state));
    assert(frame(&parser, &state, 0, 228, controller_crc(0, 228)));
    assert(state.buttons == 0 && state.turn == 100);
    assert(frame(&parser, &state, 0, 128, controller_crc(0, 128)));
    assert(state.buttons == 0 && state.turn == 0);
    return 0;
}
