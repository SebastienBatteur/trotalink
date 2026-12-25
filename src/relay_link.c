// Liaison UART avec le relais : étapes de la montre, présence du relais, PING, validation d'une
// nouvelle image. L'état, le journal et les actions de la page passent par remote.c.
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "console.h"
#include "control.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "relay_link.h"
#include "remote.h"
#include "uartlink.h"
#include "watchstep.h"

static const char *TAG = "relais";

#define RELAY_TIMEOUT_MS 3000
#define VERIFY_MS 30000   // une nouvelle image qui tourne 30 s est gardée

static bool s_pending_verify;

static void on_frame(const link_parser_t *p)
{
    uint32_t now = app_now_ms();
    switch (p->type) {
    case LINK_STEP: {
        ws_msg_t m;
        if (ws_decode(p->buf, p->len, &m)) control_on_step(&m);
        else ESP_LOGW(TAG, "message d'etape invalide (%u octets)", p->len);
        break;
    }
    case LINK_IDENT: {
        ws_ident_t m;
        if (ws_ident_decode(p->buf, p->len, &m)) control_on_watch_ident(&m);
        else ESP_LOGW(TAG, "identification de la montre invalide (%u octets)", p->len);
        break;
    }
    case LINK_HELLO:
        if (p->len >= 5) {
            app_lock();
            bool was = g_app.relay_present;
            g_app.relay_present = true;
            g_app.relay_last_ms = now;
            g_app.relay_version = (uint16_t)(p->buf[0] | (p->buf[1] << 8));
            g_app.relay_ble = p->buf[2];
            g_app.relay_rx = (uint16_t)(p->buf[3] | (p->buf[4] << 8));
            app_unlock();
            if (!was) app_event("Relais present (version %u.%u)", p->buf[1], p->buf[0]);
            // Octet 13 (relais du 2026-12-17) : n° de la connexion du champ, pour oublier
            // l'identification d'une montre partie même si une autre arrive entre deux HELLO.
            control_on_relay_field(p->buf[2] != 0, p->len >= 14 ? p->buf[13] : 0);
            control_update_seen(p->len >= 15 && p->buf[14]);   // octet 14 : mise à jour en cours (v0.3.3)
        }
        break;
    default:
        break;
    }
}

static void tick(uint32_t now)
{
    static uint32_t last_ping;
    bool ota = uartlink_ota_sending() || uartlink_ota_receiving();
    if (!ota && now - last_ping >= 1000) {
        last_ping = now;
        // PING : empreinte (8 octets) et version de cette image ; le relais s'en sert pour
        // savoir si la carte principale doit être mise à jour, et pour la page.
        const esp_app_desc_t *d = esp_app_get_description();
        uint8_t p[8 + 32];
        memcpy(p, d->app_elf_sha256, 8);
        size_t vl = strnlen(d->version, 31);
        memcpy(p + 8, d->version, vl);
        uartlink_send(LINK_PING, p, 8 + vl);
    }
    if (s_pending_verify && now > VERIFY_MS) {
        s_pending_verify = false;
        esp_ota_mark_app_valid_cancel_rollback();
        app_event("Nouvelle version validee");
    }
    app_lock();
    bool lost = g_app.relay_present && now - g_app.relay_last_ms > RELAY_TIMEOUT_MS && !ota;
    if (lost) g_app.relay_present = false;
    app_unlock();
    if (lost) app_event("Relais absent (fil debranche ?)");
    console_tick(now);
    control_update_tick(now);
    remote_tick(now);
}

static const char *ota_allow(void)
{
    static char why[48];
    // Demandé aussi à la fin du transfert ; un relais d'avant la v0.3.3 n'annonce rien : le silence commence ici.
    bool ok = control_update_begin(why, sizeof why);
    if (!ok) app_event_long("Mise a jour refusee :", why);
    else if (!uartlink_ota_receiving()) app_event("Mise a jour de la carte principale par le relais");   // demandé aussi à la fin
    return ok ? NULL : why;
}

void relay_link_start(void)
{
    esp_ota_img_states_t st;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY)
        s_pending_verify = true;
    static const uartlink_cb_t cb = {on_frame, remote_on_msg, ota_allow, tick};
    uartlink_start(&cb, 4608);   // MSG_CALL d'une séance : 4 Ko de texte
}
