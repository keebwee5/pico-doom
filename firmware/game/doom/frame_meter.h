#ifndef PICO_DOOM_FRAME_METER_H
#define PICO_DOOM_FRAME_METER_H

// Presentation rate of GAME: frames whose SPI transfer to the ST7735 has finished.
// The meter is pure logic over monotonic microsecond timestamps so that the host
// tests can drive it with synthetic intervals. On the board the timestamps come
// from time_us_64() right after doom_lcd_present() returns.

#include <stdbool.h>
#include <stdint.h>

enum {
    // A window closes on the first presentation at least this long after it opened.
    FRAME_METER_WINDOW_US = 1000000,
    // A result older than this, or a window that stays open this long, is unavailable.
    FRAME_METER_STALE_US = 3000000,
    // Value reported while no fresh measurement exists. Matches the telemetry wire.
    FRAME_METER_UNAVAILABLE = 0xffff
};

typedef struct {
    uint64_t window_start_us, result_us;
    uint32_t frames;
    uint16_t fps_x10, frame_ms_x10;
    bool started, has_result;
} frame_meter_t;

// Rounded numerator / denominator, saturated below FRAME_METER_UNAVAILABLE so that
// a measurement is never mistaken for the "unavailable" value.
static inline uint16_t frame_meter_ratio(uint64_t numerator, uint64_t denominator)
{
    uint64_t value = (2 * numerator + denominator) / (2 * denominator);
    return value >= FRAME_METER_UNAVAILABLE ? FRAME_METER_UNAVAILABLE - 1 : (uint16_t)value;
}

// Call once per completed presentation with a monotonic timestamp.
static inline void frame_meter_present(frame_meter_t *meter, uint64_t now_us)
{
    if (!meter->started || now_us - meter->window_start_us > FRAME_METER_STALE_US) {
        // First frame, or presentation resumed after a stall: start a clean window
        // instead of averaging the stall into the next result.
        meter->started = true;
        meter->window_start_us = now_us;
        meter->frames = 0;
        return;
    }
    ++meter->frames;
    const uint64_t elapsed = now_us - meter->window_start_us;
    if (elapsed < FRAME_METER_WINDOW_US)
        return;

    // frames intervals elapsed exactly between the first and the last timestamp.
    meter->fps_x10 = frame_meter_ratio((uint64_t)meter->frames * 10000000u, elapsed);
    meter->frame_ms_x10 = frame_meter_ratio(elapsed, (uint64_t)meter->frames * 100u);
    meter->result_us = now_us;
    meter->has_result = true;
    meter->window_start_us = now_us;
    meter->frames = 0;
}

// Latest result in tenths, or FRAME_METER_UNAVAILABLE when there is no fresh measurement.
static inline void frame_meter_read(const frame_meter_t *meter, uint64_t now_us,
                                    uint16_t *fps_x10, uint16_t *frame_ms_x10)
{
    const bool fresh = meter->has_result && now_us - meter->result_us <= FRAME_METER_STALE_US;
    *fps_x10 = fresh ? meter->fps_x10 : FRAME_METER_UNAVAILABLE;
    *frame_ms_x10 = fresh ? meter->frame_ms_x10 : FRAME_METER_UNAVAILABLE;
}

// Implemented by platform.c on the board. Reads the meter fed by doom_lcd_present().
void PicoDoom_ReadFrameRate(uint16_t *fps_x10, uint16_t *frame_ms_x10);

#endif
