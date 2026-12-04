#include "../firmware/game/doom/frame_meter.h"

#include <assert.h>

// Presents count frames spaced interval_us apart, starting after *now_us.
static void present(frame_meter_t *meter, uint64_t *now_us, unsigned count,
                    uint64_t interval_us)
{
    for (unsigned i = 0; i < count; ++i) {
        *now_us += interval_us;
        frame_meter_present(meter, *now_us);
    }
}

static void expect(const frame_meter_t *meter, uint64_t now_us, uint16_t fps_x10,
                   uint16_t frame_ms_x10)
{
    uint16_t fps, frame_ms;
    frame_meter_read(meter, now_us, &fps, &frame_ms);
    assert(fps == fps_x10 && frame_ms == frame_ms_x10);
}

int main(void)
{
    frame_meter_t meter = {0};
    uint64_t now = 5000000;

    const uint16_t none = FRAME_METER_UNAVAILABLE;

    // No result before the first window closes.
    expect(&meter, now, none, none);
    frame_meter_present(&meter, now);
    present(&meter, &now, 19, 50000);
    expect(&meter, now, none, none);

    // 20 intervals of 50 ms close a 1.000 s window: 20.0 fps, 50.0 ms.
    present(&meter, &now, 1, 50000);
    expect(&meter, now, 200, 500);

    // Window measured between real timestamps, not wall-clock edges:
    // 17 intervals of 58.8 ms = 0.9996 s stays open, the 18th closes at 1.0584 s.
    present(&meter, &now, 17, 58800);
    expect(&meter, now, 200, 500);
    present(&meter, &now, 1, 58800);
    expect(&meter, now, 170, 588);

    // Irregular intervals: the result is the mean over the window.
    present(&meter, &now, 1, 100000);
    present(&meter, &now, 1, 300000);
    present(&meter, &now, 1, 200000);
    present(&meter, &now, 1, 400000);
    expect(&meter, now, 40, 2500);

    // Fast output rounds to tenths: 1 s / 33 frames = 33.0 fps and 30.3 ms.
    present(&meter, &now, 33, 1000000 / 33 + 1);
    expect(&meter, now, 330, 303);

    // The value stays readable between windows and expires when presentation stops.
    expect(&meter, now + FRAME_METER_STALE_US, 330, 303);
    expect(&meter, now + FRAME_METER_STALE_US + 1, none, none);

    // After a stall longer than the stale limit the next frame opens a clean window,
    // so the stall is not averaged into a misleading low rate.
    now += FRAME_METER_STALE_US + 500000;
    frame_meter_present(&meter, now);
    expect(&meter, now, none, none);
    present(&meter, &now, 25, 40000);
    expect(&meter, now, 250, 400);

    // A single slow frame per window: 1 interval of 2.5 s = 0.4 fps, 2500.0 ms.
    present(&meter, &now, 1, 2500000);
    expect(&meter, now, 4, 25000);

    // Saturation keeps FRAME_METER_UNAVAILABLE reserved and fits 16 bits.
    assert(frame_meter_ratio(1, 1000000) == 0);
    assert(frame_meter_ratio(UINT32_MAX, 1) == FRAME_METER_UNAVAILABLE - 1);
    assert(frame_meter_ratio(0xfffe, 1) == 0xfffe);

    // Monotonic 64-bit time: no wrap handling is needed past 2^32 us (~71 min).
    frame_meter_t late = {0};
    now = (uint64_t)UINT32_MAX - 200000;
    frame_meter_present(&late, now);
    present(&late, &now, 10, 100000);
    expect(&late, now, 100, 1000);
    return 0;
}
