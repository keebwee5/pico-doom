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
    "<!doctype html>\n"
    "<html lang='es'>\n"
    "<head>\n"
    "<meta charset='utf-8'>\n"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>\n"
    "<meta name='theme-color' content='#141311'>\n"
    "<title>Pico DOOM · Telemetría</title>\n"
    "<style>\n"
    "*{box-sizing:border-box}\n"
    ":root{color-scheme:dark;--bg:#141311;--panel:#211f1b;--line:#423a30;--ink:#f8eddb;\n"
    "--muted:#c2b4a2;--accent:#ffc36d;--signal:#ffc36d}\n"
    "body{margin:0;background:var(--bg);color:var(--ink);font:1rem system-ui,sans-serif}\n"
    "main{max-width:70rem;margin:auto;padding:clamp(1rem,4vw,3rem)}\n"
    "header{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;\n"
    "gap:1rem;padding-bottom:1.25rem;border-bottom:1px solid var(--line)}\n"
    "h1,h2,p,dl{margin:0}\n"
    "h1{font-size:clamp(2rem,6vw,3.5rem);line-height:1;font-weight:950;letter-spacing:-.055em}\n"
    "h1 span{color:var(--accent)}\n"
    "h2{font-size:1rem}\n"
    "#status{display:flex;align-items:center;gap:.5rem;border:1px solid var(--line);\n"
    "border-radius:2rem;padding:.45rem .8rem;font-size:.875rem}\n"
    "#status::before{content:'';width:.55rem;height:.55rem;border-radius:50%;background:var(--signal);flex:none}\n"
    "#status[data-state=playing]{--signal:#99db9d}\n"
    "#status[data-state=uart],#status[data-state=http]{--signal:#ff9279}\n"
    ".summary,.details{display:grid;gap:1rem;margin-top:1rem}\n"
    ".summary{grid-template-columns:2fr 1fr 1fr}\n"
    ".details{grid-template-columns:3fr 2fr}\n"
    ".card{min-width:0;padding:clamp(.85rem,2.4vw,1.6rem);background:var(--panel);\n"
    "border:1px solid var(--line);border-radius:.55rem}\n"
    ".score{border-top:3px solid var(--accent);background:linear-gradient(130deg,#382719,var(--panel) 80%)}\n"
    "dt,.unit{color:var(--muted);font-size:.875rem}\n"
    "dd{margin:.35rem 0 0;font:700 clamp(1.2rem,4vw,2rem) ui-monospace,monospace;\n"
    "font-variant-numeric:tabular-nums;overflow-wrap:anywhere}\n"
    ".summary dd{font-size:clamp(1.35rem,4.8vw,3rem)}\n"
    ".score dd{color:var(--accent)}\n"
    ".fields{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:1rem .65rem;margin-top:1rem}\n"
    ".fields div{border-top:1px solid var(--line);padding-top:.65rem}\n"
    "#controller-panel{margin-top:1rem}\n"
    "@media(max-width:42rem){.details{grid-template-columns:1fr}}\n"
    "@media(max-width:32rem){.summary{grid-template-columns:repeat(2,minmax(0,1fr))}.score{grid-column:1/-1}}\n"
    "@media(max-width:21rem){.fields{grid-template-columns:repeat(2,minmax(0,1fr))}}\n"
    "</style>\n"
    "</head>\n"
    "<body>\n"
    "<main>\n"
    "<header>\n"
    "<h1>PICO <span>DOOM</span></h1>\n"
    "<p id='status' role='status' data-state='loading'>Conectando con la Pico C…</p>\n"
    "</header>\n"
    "<dl class='summary'>\n"
    "<div class='card score'><dt>Puntuación</dt><dd id='score'>—</dd></div>\n"
    "<div class='card'><dt>Mapa</dt><dd id='level'>—</dd></div>\n"
    "<div class='card'><dt>Tiempo</dt><dd id='seconds'>—</dd></div>\n"
    "</dl>\n"
    "<div class='details'>\n"
    "<section class='card' aria-labelledby='player-heading'>\n"
    "<h2 id='player-heading'>Jugador</h2>\n"
    "<dl class='fields'>\n"
    "<div><dt>Vida</dt><dd id='health'>—</dd></div>\n"
    "<div><dt>Armadura</dt><dd id='armor'>—</dd></div>\n"
    "<div><dt>Bajas</dt><dd id='kills'>—</dd></div>\n"
    "<div><dt>Objetos</dt><dd id='items'>—</dd></div>\n"
    "<div><dt>Secretos</dt><dd id='secrets'>—</dd></div>\n"
    "</dl>\n"
    "</section>\n"
    "<section class='card' aria-labelledby='performance-heading'>\n"
    "<h2 id='performance-heading'>Rendimiento</h2>\n"
    "<dl class='fields'>\n"
    "<div><dt>FPS</dt><dd id='fps'>—</dd></div>\n"
    "<div><dt>Cuadro <span class='unit'>(ms)</span></dt><dd id='frame_ms'>—</dd></div>\n"
    "</dl>\n"
    "</section>\n"
    "</div>\n"
    "<div id='controller-panel' hidden></div>\n"
    "</main>\n"
    "<script>\n"
    "const statusLine=document.getElementById('status');\n"
    "const fields=['score','level','seconds','health','armor','kills','items','secrets','fps','frame_ms'];\n"
    "const values=Object.fromEntries(fields.map(key=>[key,document.getElementById(key)]));\n"
    "const labels={\n"
    "  playing:'Partida en curso',\n"
    "  idle:'Esperando una partida',\n"
    "  uart:'GAME sin señal UART',\n"
    "  http:'Sin conexión HTTP con la Pico C'\n"
    "};\n"
    "function formatTime(seconds){\n"
    "  if(!Number.isFinite(seconds)||seconds<0)return null;\n"
    "  return Math.floor(seconds/60)+':'+String(seconds%60).padStart(2,'0');\n"
    "}\n"
    "function render(state){\n"
    "  const connected=state?.connected===true;\n"
    "  const active=connected&&state.active===true;\n"
    "  const mode=!state?'http':!connected?'uart':active?'playing':'idle';\n"
    "  if(statusLine.dataset.state!==mode){\n"
    "    statusLine.dataset.state=mode;\n"
    "    statusLine.textContent=labels[mode];\n"
    "  }\n"
    "  for(const key of fields){\n"
    "    let value=null;\n"
    "    if(key==='fps'||key==='frame_ms'){\n"
    "      if(connected&&Number.isFinite(state[key])&&state[key]>=0)\n"
    "        value=state[key].toFixed(1);\n"
    "    }else if(active){\n"
    "      if(key==='level'){\n"
    "        if(Number.isInteger(state.episode)&&Number.isInteger(state.map))\n"
    "          value='E'+state.episode+'M'+state.map;\n"
    "      }else if(key==='seconds'){\n"
    "        value=formatTime(state.seconds);\n"
    "      }else if(Number.isFinite(state[key])){\n"
    "        value=state[key];\n"
    "      }\n"
    "    }\n"
    "    const display=String(value ?? '—');\n"
    "    if(values[key].textContent!==display)values[key].textContent=display;\n"
    "  }\n"
    "}\n"
    "async function refresh(){\n"
    "  const request=new AbortController();\n"
    "  const timeout=setTimeout(()=>request.abort(),4000);\n"
    "  try{\n"
    "    const response=await fetch('/api/status',{cache:'no-store',signal:request.signal});\n"
    "    if(!response.ok)throw Error(response.status);\n"
    "    const state=await response.json();\n"
    "    if(typeof state?.connected!=='boolean'||typeof state.active!=='boolean')\n"
    "      throw Error('Respuesta de estado inválida');\n"
    "    render(state);\n"
    "  }catch{\n"
    "    render(null);\n"
    "  }finally{\n"
    "    clearTimeout(timeout);\n"
    "    setTimeout(refresh,1000);\n"
    "  }\n"
    "}\n"
    "refresh();\n"
    "</script>\n"
    "</body>\n"
    "</html>\n";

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
