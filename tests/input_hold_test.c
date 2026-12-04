#include "../firmware/server/input_hold.h"

#include <assert.h>

static telemetry_state_t snapshot(bool online, uint8_t buttons, uint8_t latched)
{
    return (telemetry_state_t){
        .version = TELEMETRY_VERSION, .controller_connected = online,
        .buttons = buttons, .buttons_latched = latched
    };
}

int main(void)
{
    input_hold_t hold = {0};
    assert(input_hold_recent(&hold, 0) == 0);

    // A 60 ms tap only appears in the latch of one 250 ms snapshot.
    telemetry_state_t tap = snapshot(true, 0, 1u << 4);
    input_hold_update(&hold, &tap, 1000);
    // A browser poll up to INPUT_HOLD_MS later still sees it.
    assert(input_hold_recent(&hold, 1000) == (1u << 4));
    assert(input_hold_recent(&hold, 1000 + INPUT_HOLD_MS - 1) == (1u << 4));
    assert(input_hold_recent(&hold, 1000 + INPUT_HOLD_MS) == 0);

    // A held button keeps refreshing; several buttons at once.
    telemetry_state_t held = snapshot(true, 0x05, 0x05);
    for (uint32_t t = 3000; t <= 4000; t += 250)
        input_hold_update(&hold, &held, t);
    assert(input_hold_recent(&hold, 4000 + INPUT_HOLD_MS - 1) == 0x05);

    // Controller lost: the hold clears at once instead of waiting 1 s.
    telemetry_state_t offline = snapshot(false, 0, 0);
    input_hold_update(&hold, &offline, 4250);
    assert(input_hold_recent(&hold, 4250) == 0);

    // Version 1 frames carry no input and also clear it.
    input_hold_update(&hold, &held, 5000);
    telemetry_state_t v1 = { .version = TELEMETRY_VERSION_V1 };
    input_hold_update(&hold, &v1, 5100);
    assert(input_hold_recent(&hold, 5100) == 0);

    // Millisecond counter wrap-around.
    input_hold_update(&hold, &tap, UINT32_MAX - 100);
    assert(input_hold_recent(&hold, 200) == (1u << 4));
    return 0;
}
