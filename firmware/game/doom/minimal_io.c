#include "config.h"
#include "doomtype.h"
#include "doom/p_saveg.h"
#include "doom/doomstat.h"
#include "d_event.h"
#include "doomkeys.h"
#include "i_input.h"
#include "m_controls.h"
#include "i_timer.h"
#include "../../input/controller_link.h"
#include "../../telemetry/link.h"
#include "frame_meter.h"

#include "hardware/uart.h"
#include "pico/stdlib.h"

#include <stddef.h>

_Static_assert(CONTROLLER_BAUD == TELEMETRY_BAUD, "UART0 requires a common baud rate");
_Static_assert(TELEMETRY_SIZE <= 32, "A telemetry frame must fit in the PL011 TX FIFO");
_Static_assert(FRAME_METER_UNAVAILABLE == TELEMETRY_METRIC_UNAVAILABLE,
               "The frame meter and the wire must agree on the unavailable value");

static void init_game_uart(void)
{
    static bool initialized;
    if (initialized)
        return;
    uart_init(uart0, CONTROLLER_BAUD);
    gpio_pull_up(GAME_RX_GPIO);
    gpio_set_function(GAME_RX_GPIO, GPIO_FUNC_UART);
    gpio_set_function(TELEMETRY_TX_GPIO, GPIO_FUNC_UART);
    key_nextweapon = ']';
    initialized = true;
}

/*
 * Controller state as GAME validated it, kept for the telemetry snapshot.
 * Written by I_GetEvent and read by PicoDoom_SendTelemetry, both on the engine
 * loop, so no locking is needed.
 */
static struct {
    uint32_t last_frame;
    bool connected;
    uint8_t buttons;
    uint8_t latched;
    int turn;
} controller_view;

static void fill_controller_snapshot(telemetry_state_t *state, uint32_t now)
{
    bool online = controller_view.connected &&
                  now - controller_view.last_frame < CONTROLLER_TIMEOUT_MS;
    state->controller_connected = online;
    if (online) {
        state->buttons = controller_view.buttons;
        state->buttons_latched = (uint8_t)(controller_view.latched | controller_view.buttons);
        state->turn = telemetry_clamp_turn(controller_view.turn);
    }
    controller_view.latched = 0;
}

static uint16_t counter_for_wire(int value)
{
    if (value < 0)
        return 0;
    return value > UINT16_MAX ? UINT16_MAX : (uint16_t)value;
}

void PicoDoom_SendTelemetry(void)
{
    static uint8_t sequence;
    static uint32_t last_send;
    uint32_t now = to_ms_since_boot(get_absolute_time());
    if (now - last_send < TELEMETRY_PERIOD_MS)
        return;

    init_game_uart();
    // An idle PL011 has room for the whole frame in its 32-byte FIFO, so the
    // writes below never wait. A busy transmitter defers the send to a later tic.
    if (uart_get_hw(uart0)->fr & UART_UARTFR_BUSY_BITS)
        return;

    telemetry_state_t state = { .sequence = sequence++ };
    fill_controller_snapshot(&state, now);
    // Presentation rate is sent in every state, including the title demo and menus.
    PicoDoom_ReadFrameRate(&state.fps_x10, &state.frame_ms_x10);
    if (gamestate == GS_LEVEL && !demoplayback && usergame) {
        const player_t *player = &players[consoleplayer];
        state.episode = gameepisode;
        state.map = gamemap;
        state.health = counter_for_wire(player->health);
        state.armor = counter_for_wire(player->armorpoints);
        state.kills = counter_for_wire(player->killcount);
        state.items = counter_for_wire(player->itemcount);
        state.secrets = counter_for_wire(player->secretcount);
        state.seconds = counter_for_wire(leveltime / TICRATE);
    }
    uint8_t frame[TELEMETRY_SIZE];
    telemetry_encode(frame, &state);
    for (unsigned i = 0; i < sizeof(frame); ++i)
        uart_get_hw(uart0)->dr = frame[i];
    last_send = now;
}

static void post_key(int key, bool pressed)
{
    event_t event = {
        .type = pressed ? ev_keydown : ev_keyup,
        .data1 = key,
        .data2 = key,
        .data3 = key
    };
    D_PostEvent(&event);
}

void I_InitInput(void) {}
void I_ShutdownInput(void) {}
void I_StartTextInput(int x, int y, int w, int h)
{
    (void)x;
    (void)y;
    (void)w;
    (void)h;
}
void I_StopTextInput(void) {}
void I_GetEvent(void)
{
    static controller_parser_t parser;
    static controller_state_t input;
    static uint32_t last_frame;
    static bool connected;
    static uint8_t previous_buttons;
    static int held_keys[BUTTON_COUNT];
    const int keys[BUTTON_COUNT] = {
        [BUTTON_W] = key_up, [BUTTON_A] = menuactive ? key_menu_left : key_strafeleft,
        [BUTTON_S] = key_down, [BUTTON_D] = menuactive ? key_menu_right : key_straferight,
        [BUTTON_FIRE] = key_fire, [BUTTON_USE] = key_use,
        [BUTTON_WEAPON] = ']', [BUTTON_MENU] = key_menu_activate
    };

    init_game_uart();

    uint32_t now = to_ms_since_boot(get_absolute_time());
    if (connected && now - last_frame >= CONTROLLER_TIMEOUT_MS) {
        input = (controller_state_t){0};
        parser = (controller_parser_t){0};
        connected = false;
        controller_view.latched = 0;
    }

    // Bound each poll to the hardware FIFO capacity.
    for (unsigned i = 0; i < 32 && uart_is_readable(uart0); ++i) {
        uint32_t word = uart_get_hw(uart0)->dr;
        if (word & ~0xffu) {
            parser = (controller_parser_t){0};
            continue;
        }
        if (controller_parse(&parser, (uint8_t)word, &input)) {
            last_frame = now;
            connected = true;
            // Keep presses shorter than a telemetry period visible to the overlay.
            controller_view.latched |= input.buttons;
        }
    }
    controller_view.last_frame = last_frame;
    controller_view.connected = connected;
    controller_view.buttons = connected ? input.buttons : 0;
    controller_view.turn = connected ? input.turn : 0;

    uint8_t changed = previous_buttons ^ input.buttons;
    for (unsigned i = 0; i < BUTTON_COUNT; ++i) {
        unsigned bit = 1u << i;
        if (!(changed & bit))
            continue;
        bool pressed = (input.buttons & bit) != 0;
        if (pressed)
            held_keys[i] = keys[i];
        post_key(held_keys[i], pressed);
        if (i == BUTTON_FIRE)
            post_key(key_menu_forward, pressed);
        if (i == BUTTON_USE)
            post_key(key_menu_confirm, pressed);
    }
    previous_buttons = input.buttons;

    if (input.turn && !menuactive && gamestate == GS_LEVEL) {
        event_t event = { .type = ev_mouse, .data2 = input.turn };
        D_PostEvent(&event);
    }
}

int overlay_menu_active(void) { return 0; }
int overlay_menu_show_fps(void) { return 0; }
void overlay_menu_render(void) {}
void overlay_menu_flush_settings(void) {}

void P_SaveGameGetExistingFlashSlotAddresses(flash_slot_info_t *slots, int count)
{
    for (int i = 0; i < count; ++i) {
        slots[i].data = NULL;
        slots[i].size = 0;
    }
}

boolean P_SaveGameWriteFlashSlot(int slot, const uint8_t *buffer,
                                unsigned int size, uint8_t *scratch)
{
    (void)slot;
    (void)buffer;
    (void)size;
    (void)scratch;
    return false;
}
