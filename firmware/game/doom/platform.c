#include "pico/stdlib.h"
#include "st7735.h"

#include <string.h>

enum { DOOM_SIDE = 128, LEFT_MARGIN = (ST7735_WIDTH - DOOM_SIDE) / 2 };
uint16_t g_fb[DOOM_SIDE * DOOM_SIDE];
int boot_active;

extern void thumby_doom_main(void);
extern const uint8_t doom1_whd_data[];

void doom_lcd_present(const uint16_t *frame)
{
    st7735_write(LEFT_MARGIN, 0, DOOM_SIDE, DOOM_SIDE, frame);
}

void doom_lcd_wait_idle(void)
{
    // The ST7735 write already waits until the last bit is sent.
}

int main(void)
{
    st7735_init();
    static const uint16_t black_band[LEFT_MARGIN * ST7735_HEIGHT];
    st7735_write(0, 0, LEFT_MARGIN, ST7735_HEIGHT, black_band);
    st7735_write(LEFT_MARGIN + DOOM_SIDE, 0, LEFT_MARGIN, ST7735_HEIGHT,
                 black_band);

    if (memcmp(doom1_whd_data, "IWHD", 4) == 0) {
        thumby_doom_main();
    }
    // Orange indicates missing WHD or an unexpected return from the engine.
    for (unsigned i = 0; i < DOOM_SIDE * DOOM_SIDE; ++i) {
        g_fb[i] = 0xfd20;
    }
    doom_lcd_present(g_fb);
    for (;;) {
        tight_loop_contents();
    }
}
