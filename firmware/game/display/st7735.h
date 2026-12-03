#ifndef ST7735_H
#define ST7735_H

#include <stdint.h>
#include <stddef.h>

enum { ST7735_WIDTH = 160, ST7735_HEIGHT = 128 };

uint32_t st7735_init(void);
/* Each write sends one in-bounds rectangle, in raster order. */
void st7735_write(unsigned x, unsigned y, unsigned width, unsigned height,
                  const uint16_t *pixels);

#endif
