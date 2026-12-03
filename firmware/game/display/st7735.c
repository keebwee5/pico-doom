#include "st7735.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

enum { PIN_CS = 17, PIN_SCK = 18, PIN_MOSI = 19, PIN_DC = 20, PIN_RESET = 21 };
_Static_assert(TFT_X_OFFSET >= 0 && TFT_X_OFFSET <= 2, "ST7735 landscape column offset");
_Static_assert(TFT_Y_OFFSET >= 0 && TFT_Y_OFFSET <= 4, "ST7735 landscape row offset");

static void command(uint8_t opcode, const uint8_t *data, size_t count)
{
    gpio_put(PIN_DC, 0);
    spi_write_blocking(spi0, &opcode, 1);
    gpio_put(PIN_DC, 1);
    if (count) {
        spi_write_blocking(spi0, data, count);
    }
}

uint32_t st7735_init(void)
{
    gpio_init(PIN_CS);
    gpio_put(PIN_CS, 1);
    gpio_set_dir(PIN_CS, GPIO_OUT);
    gpio_init(PIN_DC);
    gpio_set_dir(PIN_DC, GPIO_OUT);
    gpio_init(PIN_RESET);
    gpio_put(PIN_RESET, 1);
    gpio_set_dir(PIN_RESET, GPIO_OUT);
    spi_init(spi0, 1000000);
    gpio_set_function(PIN_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);

    gpio_put(PIN_RESET, 0);
    sleep_ms(20);
    gpio_put(PIN_RESET, 1);
    sleep_ms(120);
    gpio_put(PIN_CS, 0);
    command(0x11, NULL, 0);  // Sleep out
    sleep_ms(120);
    const uint8_t pixel_format = 0x05;
    const uint8_t orientation = TFT_MADCTL;
    command(0x3a, &pixel_format, 1);
    command(0x36, &orientation, 1);
    command(0x13, NULL, 0);  // Normal display
    command(0x29, NULL, 0);  // Display on
    gpio_put(PIN_CS, 1);
    return spi_set_baudrate(spi0, TFT_SPI_HZ);
}

void st7735_write(unsigned x, unsigned y, unsigned width, unsigned height,
                  const uint16_t *pixels)
{
    if (!width || !height || x >= ST7735_WIDTH || y >= ST7735_HEIGHT ||
        width > ST7735_WIDTH - x || height > ST7735_HEIGHT - y) {
        return;
    }
    x += TFT_X_OFFSET;
    y += TFT_Y_OFFSET;
    const uint8_t columns[] = {0, x, 0, x + width - 1};
    const uint8_t rows[] = {0, y, 0, y + height - 1};
    gpio_put(PIN_CS, 0);
    command(0x2a, columns, sizeof(columns));
    command(0x2b, rows, sizeof(rows));
    command(0x2c, NULL, 0);

    // The SPI peripheral shifts the high byte first in 16-bit mode.
    spi_set_format(spi0, 16, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    spi_write16_blocking(spi0, pixels, width * height);
    spi_set_format(spi0, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_put(PIN_CS, 1);
}
