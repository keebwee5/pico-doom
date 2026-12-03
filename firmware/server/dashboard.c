#include "dashboard.h"

#include "lwip/apps/fs.h"
#include "lwip/apps/httpd.h"
#include "lwip/mem.h"
#include "lwip/netif.h"
#include "pico/cyw43_arch.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>

#ifdef DOOM_WIFI_CONFIG
#include "server_wifi_config.h"
#else
#define DOOM_WIFI_SSID ""
#define DOOM_WIFI_PASSWORD ""
#endif

static bool wifi_ready;
static const char *wifi_unavailable;
static uint32_t next_attempt;
static const telemetry_state_t *latest;
static bool uart_connected;

static const char page[] =
    "HTTP/1.0 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n"
    "Cache-Control: no-store\r\nConnection: close\r\n\r\n"
    "<!doctype html><html lang='es'><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>Pico DOOM</title><style>"
    "body{margin:0 auto;padding:2rem 1.25rem;max-width:40rem;"
    "background:#161419;color:#f7eee8;font:1rem system-ui}"
    "h1{color:#ff8c61}dl{display:grid;grid-template-columns:repeat(auto-fit,minmax(8rem,1fr));gap:1rem}"
    "[hidden]{display:none}dl div{padding:1rem;background:#26222a;border-radius:.4rem}dd{margin:.4rem 0 0;font-size:1.5rem}"
    "</style><h1>Pico DOOM</h1><p id='status' role='status'>Conectando con la Pico C…</p>"
    "<dl id='metrics' hidden></dl><script>"
    "const statusLine=document.querySelector('#status'),metrics=document.querySelector('#metrics');"
    "const fields=[['level','Mapa'],['health','Vida'],['armor','Armadura'],['kills','Bajas'],"
    "['items','Objetos'],['secrets','Secretos'],['seconds','Tiempo (s)'],['score','Puntuación']];"
    "const values={};for(const [key,label] of fields){"
    "const box=document.createElement('div'),term=document.createElement('dt');"
    "term.textContent=label;values[key]=document.createElement('dd');"
    "box.append(term,values[key]);metrics.append(box)}"
    "async function refresh(){try{"
    "const response=await fetch('/api/status',{cache:'no-store',signal:AbortSignal.timeout(4000)});"
    "if(!response.ok)throw Error(response.status);const state=await response.json();"
    "metrics.hidden=!state.active;"
    "statusLine.textContent=state.active?'Partida en curso':"
    "state.connected?'Esperando una partida':'GAME sin señal UART';"
    "if(state.active){state.level='E'+state.episode+'M'+state.map;"
    "for(const [key] of fields)values[key].textContent=state[key]}"
    "}catch{metrics.hidden=true;statusLine.textContent='Sin conexión con la Pico C'}"
    "setTimeout(refresh,1000)}refresh();</script></html>";

static const char api_header[] =
    "HTTP/1.0 200 OK\r\nContent-Type: application/json\r\n"
    "Cache-Control: no-store\r\nConnection: close\r\n\r\n";

int fs_open_custom(struct fs_file *file, const char *name)
{
    *file = (struct fs_file){ .flags = FS_FILE_FLAGS_HEADER_INCLUDED };
    if (strcmp(name, "/index.html") == 0 || strcmp(name, "/") == 0) {
        file->data = page;
        file->len = sizeof(page) - 1;
    } else if (strcmp(name, "/api/status") == 0) {
        const unsigned capacity = 384;
        char *response = mem_malloc(capacity);
        if (!response)
            return 0;
        bool active = uart_connected && latest->map != 0;
        int len;
        if (active) {
            len = snprintf(response, capacity,
                           "%s{\"connected\":true,\"active\":true,\"episode\":%u,\"map\":%u,"
                           "\"health\":%u,\"armor\":%u,\"kills\":%u,\"items\":%u,\"secrets\":%u,"
                           "\"seconds\":%u,\"score\":%" PRId32 ",\"sequence\":%u}",
                           api_header, latest->episode, latest->map, latest->health,
                           latest->armor, latest->kills, latest->items, latest->secrets,
                           latest->seconds, telemetry_score(latest), latest->sequence);
        } else {
            len = snprintf(response, capacity, "%s{\"connected\":%s,\"active\":false}",
                           api_header, uart_connected ? "true" : "false");
        }
        if (len < 0 || (unsigned)len >= capacity) {
            mem_free(response);
            return 0;
        }
        file->data = response;
        file->len = len;
    } else {
        return 0;
    }
    file->index = file->len;
    return 1;
}

void fs_close_custom(struct fs_file *file)
{
    if (file->data != page)
        mem_free((void *)file->data);
}

void dashboard_init(void)
{
    if (DOOM_WIFI_SSID[0] == '\0') {
        wifi_unavailable = "disabled (no Wi-Fi configuration)";
        return;
    }
    if (cyw43_arch_init() != 0) {
        wifi_unavailable = "radio initialization failed";
        return;
    }
    cyw43_arch_enable_sta_mode();
    httpd_init();
    next_attempt = to_ms_since_boot(get_absolute_time());
    wifi_ready = true;
}

static const char *wifi_status_message(int status)
{
    switch (status) {
        case CYW43_LINK_DOWN: return "disconnected";
        case CYW43_LINK_JOIN: return "joining network";
        case CYW43_LINK_NOIP: return "connected, waiting for DHCP";
        case CYW43_LINK_NONET: return "network not found";
        case CYW43_LINK_BADAUTH: return "authentication failed";
        case CYW43_LINK_FAIL: return "connection failed";
        default: return "unknown link status";
    }
}

void dashboard_poll(const telemetry_state_t *state, bool connected, uint32_t now)
{
    static int previous_status = INT_MIN;
    static uint32_t last_report;

    if (!wifi_ready) {
        if (now - last_report >= 10000) {
            printf("Wi-Fi: %s\n", wifi_unavailable);
            last_report = now;
        }
        return;
    }

    latest = state;
    uart_connected = connected;
    cyw43_arch_poll();

    int status = cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
    if (status != previous_status || now - last_report >= 10000) {
        if (status == CYW43_LINK_UP) {
            printf("Dashboard: http://%s/\n", ip4addr_ntoa(netif_ip4_addr(netif_default)));
        } else {
            printf("Wi-Fi: %s\n", wifi_status_message(status));
        }
        last_report = now;
    }

    if (status != CYW43_LINK_UP &&
        (previous_status == CYW43_LINK_UP || (int32_t)(now - next_attempt) >= 0)) {
        const uint32_t auth = DOOM_WIFI_PASSWORD[0] ? CYW43_AUTH_WPA2_AES_PSK : CYW43_AUTH_OPEN;
        int result = cyw43_arch_wifi_connect_async(DOOM_WIFI_SSID, DOOM_WIFI_PASSWORD, auth);
        if (result != 0)
            printf("Wi-Fi: could not start join (%d)\n", result);
        next_attempt = now + 20000;
    }
    previous_status = status;
}
