#include "mainlink.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "auth.h"
#include "bundle.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "freertos/semphr.h"
#include "jlog.h"
#include "link.h"
#include "net.h"
#include "quiet.h"
#include "uartlink.h"
#include "watchstep.h"

static const char *TAG = "principale";

#define VERIFY_MS 30000   // nouvelle image du relais : annulée sans PING de la carte principale en 30 s
#define PRESENT_MS 3000

static char s_state[2048];
static size_t s_state_len;
static char s_prof[1400];   // profils par montre (JSON de la carte principale)
static size_t s_prof_len;
#define ESSAI_MAX 3000
static char *s_essai;   // derniers résultats de l'essai du matériel ; tampon pris au 1er essai, rarement fait
static size_t s_essai_len;
static uint32_t s_state_ms;
static uint32_t s_ping_ms;
static uint8_t s_main_sha[8];
static char s_main_ver[33];
static bool s_main_known;
static bool s_pending_verify;
static volatile uint16_t s_rx_count;
extern volatile bool g_ble_connected;   // main.c

// ---------- appels (une action de la page à la fois) ----------
static SemaphoreHandle_t s_call_lock, s_call_done;
static uint8_t s_call_id;
static char *s_call_out;
static size_t s_call_n;

// Dernière identification de la montre connectée, renvoyée toutes les 10 s (la carte principale a
// pu redémarrer depuis ; la montre ne l'envoie qu'une fois par connexion). Oubliée à la déconnexion.
static uint8_t s_ident[20], s_ident_seq;   // s_ident_seq : n° de la connexion qui l'a envoyée
static volatile bool s_ident_ok;

// HELLO : version, état BLE, étapes reçues, empreinte (8 octets) de cette image, n° de la connexion du
// champ (octet 13 ; une nouvelle connexion efface l'identification sur la carte principale), mise à jour en cours
// (octet 14 : la carte principale garde son Bluetooth coupé tant qu'il vaut 1).
// Préparé et envoyé sous verrou : un HELLO de la connexion d'avant ne peut pas partir après le nouveau.
static SemaphoreHandle_t s_hello_lock;
static uint8_t s_hello_seq;

static void send_hello(bool only_new)
{
    xSemaphoreTake(s_hello_lock, portMAX_DELAY);
    uint8_t seq = g_ble_conn_seq;
    if (!only_new || seq != s_hello_seq) {
        uint16_t rx = s_rx_count;
        uint8_t h[15] = {RELAY_VERSION & 0xFF, RELAY_VERSION >> 8, g_ble_connected ? 1 : 0, (uint8_t)rx,
                         (uint8_t)(rx >> 8)};
        memcpy(h + 5, esp_app_get_description()->app_elf_sha256, 8);
        h[13] = seq;
        h[14] = quiet_on();
        uartlink_send(LINK_HELLO, h, sizeof h);
        s_hello_seq = seq;
    }
    xSemaphoreGive(s_hello_lock);
}

// Une identification ou une étape d'une nouvelle connexion part toujours après le HELLO qui l'annonce :
// sinon il effacerait l'identification qui vient d'arriver (étapes ignorées jusqu'à 10 s avec une montre
// suivie imposée).
void mainlink_send_ident(const uint8_t *msg, size_t n)
{
    if (n != sizeof s_ident) return;
    send_hello(true);
    xSemaphoreTake(s_hello_lock, portMAX_DELAY);
    memcpy(s_ident, msg, n);
    s_ident_seq = g_ble_conn_seq;
    s_ident_ok = true;
    uartlink_send(LINK_IDENT, msg, n);
    xSemaphoreGive(s_hello_lock);
}

// Renvoi périodique, sous le même verrou que les HELLO : l'identification d'une montre partie ne peut pas
// suivre le HELLO de la connexion d'après.
static void resend_ident(void)
{
    xSemaphoreTake(s_hello_lock, portMAX_DELAY);
    if (s_ident_ok && s_ident_seq == s_hello_seq && s_ident_seq == g_ble_conn_seq)
        uartlink_send(LINK_IDENT, s_ident, sizeof s_ident);
    xSemaphoreGive(s_hello_lock);
}

void mainlink_forget_ident(void) { s_ident_ok = false; }

void mainlink_send_step(const uint8_t *msg, size_t n)
{
    s_rx_count++;
    send_hello(true);
    uartlink_send(LINK_STEP, msg, n);
}

bool mainlink_present(void) { return s_ping_ms && app_now_ms() - s_ping_ms < PRESENT_MS; }

size_t mainlink_state(char *out, size_t n, uint32_t max_age_ms)
{
    app_lock();
    size_t k = 0;
    if (s_state_len && app_now_ms() - s_state_ms < max_age_ms && s_state_len < n) {
        memcpy(out, s_state, s_state_len + 1);
        k = s_state_len;
    }
    app_unlock();
    return k;
}

// 1 si `key` (ex. "\"ready\":") est suivi de 1 après `after` dans l'état ; 0 sinon.
static bool state_flag(const char *after, const char *key)
{
    const char *p = after ? strstr(s_state, after) : s_state;
    p = p ? strstr(p, key) : NULL;
    return p && p[strlen(key)] == '1';
}

uint8_t mainlink_watch_status(void)
{
    uint8_t f = 0;
    app_lock();
    if (s_state_len && app_now_ms() - s_state_ms < 3000) {
        f = WS_ST_VALID;
        if (state_flag("\"tm\":{", "\"ready\":")) f |= WS_ST_TM_READY;
        if (state_flag("\"wf\":{", "\"notm\":")) f |= WS_ST_NO_TM;
        if (strstr(s_state, "\"mode\":\"montre\"")) f |= WS_ST_WATCH;
    }
    app_unlock();
    return f;
}

size_t mainlink_profiles(char *out, size_t n)
{
    size_t k = 0;
    app_lock();
    if (s_prof_len && s_prof_len < n) {
        memcpy(out, s_prof, s_prof_len + 1);
        k = s_prof_len;
    }
    app_unlock();
    return k;
}

size_t mainlink_essai(char *out, size_t n)
{
    app_lock();
    size_t k = 0;
    if (s_essai_len && s_essai_len < n) {
        memcpy(out, s_essai, s_essai_len + 1);
        k = s_essai_len;
    }
    app_unlock();
    return k;
}

bool mainlink_main_image(uint8_t sha8[8], char *ver, size_t vn)
{
    app_lock();
    bool k = s_main_known;
    if (k) {
        memcpy(sha8, s_main_sha, 8);
        if (ver) snprintf(ver, vn, "%s", s_main_ver);
    }
    app_unlock();
    return k;
}

bool mainlink_call(const char *path, const char *body, char *out, size_t n, uint32_t timeout_ms)
{
    size_t pl = strlen(path), bl = strlen(body);
    if (pl + bl + 2 > 4600) return false;
    char *m = malloc(pl + bl + 2);
    if (!m) return false;
    memcpy(m, path, pl + 1);
    memcpy(m + pl + 1, body, bl + 1);
    xSemaphoreTake(s_call_lock, portMAX_DELAY);
    xSemaphoreTake(s_call_done, 0);
    s_call_out = out;
    s_call_n = n;
    s_call_id++;
    uartlink_send_msg(MSG_CALL, s_call_id, m, pl + bl + 2);
    free(m);
    bool ok = xSemaphoreTake(s_call_done, pdMS_TO_TICKS(timeout_ms)) == pdTRUE;
    s_call_out = NULL;
    xSemaphoreGive(s_call_lock);
    return ok;
}

static void factory_task(void *arg)
{
    vTaskDelay(pdMS_TO_TICKS(1500));   // laisse partir la réponse (page ou console)
    // Journal des séances aussi : rien ne reste avant de donner le boîtier. Marque « journal de ce boîtier » retirée
    // d'abord : un journal qui ne s'efface pas n'est plus jamais relu (effacé de nouveau au démarrage, fermé tant que
    // ça échoue). Réglages (NVS) qui ne s'effacent pas : remise à zéro ratée, on ne redémarre pas et on le dit.
    jr_reset_t r = jlog_factory_reset();
    if (r == JR_RESET_UNSAFE || r == JR_RESET_SETTINGS_KEPT) {
        ESP_LOGE(TAG, "remise a zero incomplete (%d) : flash en panne, pas de redemarrage", (int)r);
        // Événements de 87 caractères au plus (journal de la page) : chaque commande complète sur sa ligne.
        app_event("Remise a zero %s : reglages pas effaces, pas de redemarrage",
                  r == JR_RESET_UNSAFE ? "IMPOSSIBLE (rien efface)" : "INCOMPLETE");
        app_event("Effacez le relais par USB : esptool erase-region 0x9000 0x6000");
        app_event("puis : esptool erase-region 0x3E0000 0x20000");
        vTaskDelete(NULL);
    }
    ESP_LOGW(TAG, "remise a zero : %s, redemarrage",
             r == JR_RESET_OK ? "tout efface" : "journal ferme, reefface au demarrage");
    vTaskDelay(pdMS_TO_TICKS(100));
    esp_restart();
}

const char *relay_factory_reset(void)
{
    static bool started;
    if (started) return NULL;
    if (bundle_busy() || uartlink_ota_sending() || uartlink_ota_receiving()) return "mise a jour en cours";
    started = true;
    app_event("Remise a zero complete du relais : redemarrage");
    xTaskCreate(factory_task, "usine", 3072, NULL, 2, NULL);
    return NULL;
}

// Commandes de la console de la carte principale (accès physique).
static void relay_cmd(uint8_t id, const char *cmd)
{
    char r[256];
    if (relay_updating() && strcmp(cmd, "wifi")) {
        snprintf(r, sizeof r, "refuse : mise a jour en cours");
    } else if (!strcmp(cmd, "usine")) {
        const char *why = relay_factory_reset();
        snprintf(r, sizeof r, "%s", why ? why : "relais remis a zero, redemarrage");
    } else if (!strcmp(cmd, "code_efface")) {
        auth_reset();
        snprintf(r, sizeof r, "code d'acces efface");
    } else if (!strcmp(cmd, "wifi_oublie")) {
        net_set_home("", "");
        snprintf(r, sizeof r, "Wi-Fi maison oublie");
    } else if (!strcmp(cmd, "wifi")) {
        net_status_json(r, sizeof r);
    } else if (!strncmp(cmd, "champ_refuse", 12)) {   // montre non suivie (profils), suivi du n° de sa connexion
        relay_field_refuse((uint8_t)atoi(cmd + 12));
        snprintf(r, sizeof r, "champ deconnecte");
    } else {
        snprintf(r, sizeof r, "commande inconnue");
    }
    uartlink_send_msg(MSG_CMD_RESULT, id, r, strlen(r));
}

static void on_msg(uint8_t kind, uint8_t id, const uint8_t *d, size_t n)
{
    switch (kind) {
    case MSG_STATE:
        if (n < sizeof s_state) {
            app_lock();
            memcpy(s_state, d, n);
            s_state[n] = 0;
            s_state_len = n;
            s_state_ms = app_now_ms();
            app_unlock();
        }
        break;
    case MSG_EVENT:
        app_event_text((const char *)d);
        break;
    case MSG_PROF:
        if (n < sizeof s_prof) {
            app_lock();
            memcpy(s_prof, d, n);
            s_prof[n] = 0;
            s_prof_len = n;
            app_unlock();
        }
        break;
    case MSG_ESSAI:
        if (!s_essai) s_essai = malloc(ESSAI_MAX);
        if (s_essai && n < ESSAI_MAX) {
            app_lock();
            memcpy(s_essai, d, n);
            s_essai[n] = 0;
            s_essai_len = n;
            app_unlock();
        }
        break;
    case MSG_HIST:
        if (n >= 9) {
            hist_point_t p = {(uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24),
                              (uint16_t)(d[4] | (d[5] << 8)), (uint16_t)(d[6] | (d[7] << 8)), d[8],
                              n >= 11 ? d[9] : 0, n >= 11 ? d[10] : 0};   // 9 octets avant la v0.3.4
            app_lock();
            history_add(&p);
            app_unlock();
            jlog_point(p.belt_cs, p.target_cs, p.hr);
        }
        break;
    case MSG_HIST_RESET:
        app_lock();
        history_reset();
        app_unlock();
        jlog_run_start();
        break;
    case MSG_RESULT:
        if (s_call_out && id == s_call_id) {
            snprintf(s_call_out, s_call_n, "%s", (const char *)d);
            xSemaphoreGive(s_call_done);
        }
        break;
    case MSG_CMD:
        relay_cmd(id, (const char *)d);
        break;
    default:
        break;
    }
}

static void on_frame(const link_parser_t *p)
{
    if (p->type != LINK_PING) return;
    bool first = !mainlink_present();
    app_lock();
    s_ping_ms = app_now_ms();
    if (p->len >= 8) {
        memcpy(s_main_sha, p->buf, 8);
        size_t vl = p->len - 8u < sizeof s_main_ver - 1 ? p->len - 8u : sizeof s_main_ver - 1;
        memcpy(s_main_ver, p->buf + 8, vl);
        s_main_ver[vl] = 0;
        s_main_known = true;
    }
    app_unlock();
    if (first) app_event("Carte principale presente (%s)", s_main_ver);
    if (s_pending_verify) {
        s_pending_verify = false;
        esp_ota_mark_app_valid_cancel_rollback();
        app_event("Nouvelle version du relais validee (la carte principale repond)");
    }
}

static void tick(uint32_t now)
{
    static uint32_t last_hello, last_seen;
    bool ota = uartlink_ota_sending() || uartlink_ota_receiving();
    if (now - last_hello >= 1000 && !ota) {
        last_hello = now;
        send_hello(false);
        static uint8_t k;
        if (s_ident_ok && ++k % 10 == 0) resend_ident();
    }
    bool present = mainlink_present();
    if (last_seen && !present && !ota && !bundle_busy()) {
        app_event("Carte principale absente (fil ou alimentation ?)");
        last_seen = 0;
    }
    if (present) last_seen = now;
    if (s_pending_verify && now > VERIFY_MS) {
        ESP_LOGE(TAG, "pas de PING de la carte principale : retour a l'ancienne version");
        esp_ota_mark_app_invalid_rollback_and_reboot();
    }
}

// Le relais n'est mis à jour par la carte principale (outil PC) que si elle le demande : toujours permis.
static const char *ota_allow(void) { return bundle_busy() ? "le relais installe deja un paquet" : NULL; }

void mainlink_start(void)
{
    esp_ota_img_states_t st;
    if (esp_ota_get_state_partition(esp_ota_get_running_partition(), &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY)
        s_pending_verify = true;
    s_call_lock = xSemaphoreCreateMutex();
    s_hello_lock = xSemaphoreCreateMutex();
    s_call_done = xSemaphoreCreateBinary();
    static const uartlink_cb_t cb = {on_frame, on_msg, ota_allow, tick};
    uartlink_start(&cb, ESSAI_MAX);   // le plus long des messages reçus (résultats d'essai)
}
