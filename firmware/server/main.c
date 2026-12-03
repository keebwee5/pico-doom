#include "dashboard.h"

#include "hardware/uart.h"
#include "pico/stdlib.h"

#include <inttypes.h>
#include <stdio.h>

int main(void)
{
    telemetry_parser_t parser = {0};
    telemetry_state_t state = {0};
    bool connected = false;
    uint32_t last_frame = 0;

    stdio_init_all();
    uart_init(uart0, TELEMETRY_BAUD);
    gpio_pull_up(TELEMETRY_RX_GPIO);
    gpio_set_function(TELEMETRY_RX_GPIO, GPIO_FUNC_UART);

    dashboard_init();

    while (true) {
        uint32_t now = to_ms_since_boot(get_absolute_time());
        if (connected && now - last_frame >= TELEMETRY_TIMEOUT_MS) {
            connected = false;
            parser = (telemetry_parser_t){0};
            puts("GAME offline");
        }
        for (unsigned i = 0; i < 32 && uart_is_readable(uart0); ++i) {
            uint32_t word = uart_get_hw(uart0)->dr;
            if (word & ~0xffu) {
                parser = (telemetry_parser_t){0};
                continue;
            }
            if (!telemetry_parse(&parser, (uint8_t)word, &state))
                continue;
            if (!connected)
                puts("GAME online");
            connected = true;
            last_frame = now;
            if (state.map == 0) {
                printf("seq=%u waiting for a player level\n", state.sequence);
            } else {
                printf("seq=%u E%uM%u hp=%u armor=%u kills=%u items=%u secrets=%u time=%us score=%" PRId32 "\n",
                       state.sequence, state.episode, state.map, state.health, state.armor,
                       state.kills, state.items, state.secrets, state.seconds,
                       telemetry_score(&state));
            }
        }
        dashboard_poll(&state, connected, now);
        sleep_ms(1);
    }
}
