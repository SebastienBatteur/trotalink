#include "quiet.h"
#include <string.h>
#include "app.h"
#include "bundle.h"
#include "esp_bt.h"
#include "esp_heap_caps.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "net.h"
#include "netfilter.h"
#include "nvs.h"
#include "quiet_hook.h"
#include "uartlink.h"
#include "web.h"

#define NS "maj"

static nf_rule_t s_rule;
static bool s_via_ap;
static volatile bool s_filter, s_on;

bool quiet_on(void) { return s_on; }

bool relay_updating(void) { return bundle_busy() || uartlink_ota_sending() || uartlink_ota_receiving(); }

// Appelé par lwIP pour chaque paquet IPv4 reçu (tâche tcpip). 1 : paquet pris (et libéré) ici.
int quiet_ip4_input(struct pbuf *p, struct netif *in)
{
    if (!s_filter || nf_keep(&s_rule, p->payload, p->len)) return 0;
    pbuf_free(p);
    return 1;
}

void quiet_set_peer(const uint8_t ip[4], uint16_t port, bool via_ap)
{
    if (s_on) return;
    memcpy(s_rule.peer, ip, 4);
    s_rule.peer_port = port;
    s_rule.internet = port == 0;
    s_via_ap = via_ap;
}

void quiet_begin(void)
{
    if (s_on) return;
    s_on = true;
    unsigned free0 = (unsigned)esp_get_free_heap_size();
    s_filter = true;                       // plus aucun paquet des autres appareils
    web_drop_others(s_rule.peer, s_rule.peer_port);   // leurs demandes déjà reçues libèrent leurs tampons
    relay_ble_stop();
    net_quiet(s_via_ap, s_rule.internet);
    // Sans Bluetooth, la radio peut écouter le Wi-Fi en continu (interdit par ESP-IDF tant qu'il tourne).
    if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_IDLE) esp_wifi_set_ps(WIFI_PS_NONE);
    app_event("Mise a jour : Bluetooth coupe, autres appareils ignores");
    app_event("Memoire libre : %u -> %u octets (plus grand bloc %u)", free0, (unsigned)esp_get_free_heap_size(),
              (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}

void quiet_restart(const char *err, uint32_t delay_ms)
{
    nvs_handle_t h;
    if (err && nvs_open(NS, NVS_READWRITE, &h) == ESP_OK) {
        nvs_set_str(h, "err", err);
        nvs_commit(h);
        nvs_close(h);
    }
    vTaskDelay(pdMS_TO_TICKS(delay_ms));
    esp_restart();
}

void quiet_start_report(void)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return;
    static char m[256];   // motif complet (~200 caractères au plus)
    size_t n = sizeof m;
    esp_err_t e = nvs_get_str(h, "err", m, &n);
    if (e == ESP_OK) app_event_long("Mise a jour echouee avant le redemarrage :", m);
    if (e != ESP_ERR_NVS_NOT_FOUND) {
        nvs_erase_key(h, "err");
        nvs_commit(h);
    }
    nvs_close(h);
}
