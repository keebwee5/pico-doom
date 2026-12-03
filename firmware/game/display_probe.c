#include "st7735.h"
#include "pico/stdlib.h"

#include <inttypes.h>
#include <stdio.h>

enum { ROWS_PER_BLOCK = 8, SAMPLE_COUNT = 32 };
static uint16_t pixels[ROWS_PER_BLOCK * ST7735_WIDTH];

static void draw_block(unsigned row, unsigned frame)
{
    static const uint16_t bars[] = {0xf800, 0x07e0, 0x001f, 0xffff};
    for (unsigned line = 0; line < ROWS_PER_BLOCK; ++line) {
        const unsigned y = row + line;
        for (unsigned x = 0; x < ST7735_WIDTH; ++x) {
            uint16_t color = bars[x / 40];
            if (y >= 64) {
                const unsigned shade = x * 31 / 159;
                color = (shade << 11) | ((shade * 2) << 5) | shade;
            }
            if (y < 12 && x < 12) {
                color = 0xffe0;  // Asymmetric orientation marker.
            }
            if (y >= 88 && y < 104 && x >= frame % 144 && x < frame % 144 + 16) {
                color = 0xf81f;
            }
            if (x == 0 || y == 0 || x == ST7735_WIDTH - 1 || y == ST7735_HEIGHT - 1) {
                color = 0xffff;
            }
            pixels[line * ST7735_WIDTH + x] = color;
        }
    }
}

int main(void)
{
    stdio_init_all();
    const uint32_t baud = st7735_init();
    uint32_t samples[SAMPLE_COUNT];
    uint64_t total_frame_us = 0;
    for (unsigned frame = 0;; ++frame) {
        const uint64_t start = time_us_64();
        uint32_t transfer_us = 0;
        for (unsigned y = 0; y < ST7735_HEIGHT; y += ROWS_PER_BLOCK) {
            draw_block(y, frame);
            const uint64_t before = time_us_64();
            st7735_write(0, y, ST7735_WIDTH, ROWS_PER_BLOCK, pixels);
            transfer_us += (uint32_t)(time_us_64() - before);
        }
        total_frame_us += time_us_64() - start;
        samples[frame % SAMPLE_COUNT] = transfer_us;
        if (frame % SAMPLE_COUNT == SAMPLE_COUNT - 1) {
            for (unsigned i = 1; i < SAMPLE_COUNT; ++i) {
                const uint32_t value = samples[i];
                unsigned j = i;
                while (j && samples[j - 1] > value) {
                    samples[j] = samples[j - 1];
                    --j;
                }
                samples[j] = value;
            }
            const uint32_t median = (samples[15] + samples[16]) / 2;
            printf("spi_hz=%" PRIu32 " bytes=40960 transfer_us_min/median/max="
                   "%" PRIu32 "/%" PRIu32 "/%" PRIu32
                   " payload_Bps=%" PRIu32 " avg_frame_us=%" PRIu64 "\n",
                   baud, samples[0], median, samples[31],
                   (uint32_t)(40960000000ull / median), total_frame_us / SAMPLE_COUNT);
            total_frame_us = 0;
        }
    }
}
