#include "../input/controller_link.h"

#include "hardware/adc.h"
#include "hardware/uart.h"
#include "pico/stdlib.h"

enum {
    TURN_GPIO = 26, TURN_ADC = 0, ADC_MAX = 4095,
    CENTER_MIN = 1024, CENTER_MAX = 3071, CALIBRATION_SAMPLES = 128,
    DEAD_ZONE = 160, DEBOUNCE_MS = 8
};

static const unsigned button_gpio[BUTTON_COUNT] = {
    [BUTTON_W] = 2, [BUTTON_A] = 3, [BUTTON_S] = 4, [BUTTON_D] = 5,
    [BUTTON_FIRE] = 6, [BUTTON_USE] = 7, [BUTTON_WEAPON] = 8, [BUTTON_MENU] = 9
};

static int turn_axis(int sample, int center)
{
    int offset = sample - center;
    if (offset > DEAD_ZONE)
        return (offset - DEAD_ZONE) * CONTROLLER_AXIS_MAX /
               (ADC_MAX - center - DEAD_ZONE);
    if (offset < -DEAD_ZONE)
        return (offset + DEAD_ZONE) * CONTROLLER_AXIS_MAX / (center - DEAD_ZONE);
    return 0;
}

int main(void)
{
    for (unsigned i = 0; i < BUTTON_COUNT; ++i) {
        gpio_init(button_gpio[i]);
        gpio_set_dir(button_gpio[i], GPIO_IN);
        gpio_pull_up(button_gpio[i]);
    }

    adc_init();
    adc_gpio_init(TURN_GPIO);
    adc_select_input(TURN_ADC);
    int center_sum = 0;
    for (unsigned i = 0; i < CALIBRATION_SAMPLES; ++i) {
        center_sum += adc_read();
        sleep_ms(1);
    }
    int center = center_sum / CALIBRATION_SAMPLES;
    if (center < CENTER_MIN || center > CENTER_MAX)
        center = ADC_MAX / 2;

    uart_init(uart0, CONTROLLER_BAUD);
    gpio_set_function(CONTROLLER_TX_GPIO, GPIO_FUNC_UART);

    uint8_t candidate = 0;
    uint8_t stable = 0;
    uint32_t changed_at[BUTTON_COUNT] = {0};
    uint32_t last_send = to_ms_since_boot(get_absolute_time());
    int filtered = center;

    while (true) {
        uint32_t now = to_ms_since_boot(get_absolute_time());
        for (unsigned i = 0; i < BUTTON_COUNT; ++i) {
            uint8_t bit = (uint8_t)(1u << i);
            bool pressed = !gpio_get(button_gpio[i]);
            if (pressed != ((candidate & bit) != 0)) {
                candidate ^= bit;
                changed_at[i] = now;
            } else if (now - changed_at[i] >= DEBOUNCE_MS) {
                stable = (stable & ~bit) | (candidate & bit);
            }
        }

        filtered = (3 * filtered + adc_read() + 2) / 4;
        if (now - last_send >= CONTROLLER_PERIOD_MS && !(uart_get_hw(uart0)->fr & UART_UARTFR_BUSY_BITS)) {
            uint8_t axis = (uint8_t)(turn_axis(filtered, center) + CONTROLLER_AXIS_BIAS);
            const uint8_t frame[] = { CONTROLLER_SYNC, stable, axis,
                                      controller_crc(stable, axis) };
            // The idle UART has room for the entire frame in its TX FIFO.
            uart_write_blocking(uart0, frame, sizeof(frame));
            last_send = now;
        }
        sleep_ms(1);
    }
}
