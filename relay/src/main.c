// Trotalink — relais : étapes du champ de données Connect IQ (Bluetooth) vers la carte principale,
// et Wi-Fi, page web, code d'accès, historique, mises à jour des deux cartes (la carte principale
// garde le tapis, la montre et la sécurité).
#include <string.h>
#include "driver/gpio.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "app.h"
#include "auth.h"
#include "bundle.h"
#include "ghupdate.h"
#include "jlog.h"
#include "mainlink.h"
#include "net.h"
#include "provision.h"
#include "quiet.h"
#include "watchauth.h"
#include "esp_random.h"
#include "uartlink.h"
#include "web.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "nvs_flash.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "watchstep.h"

static volatile uint32_t s_led_flash_ms;   // dernière étape reçue (voyant)

static const char *TAG = "relais";

static uint8_t s_own_addr;
volatile bool g_ble_connected;
volatile uint8_t g_ble_conn_seq;   // n° de la connexion du champ (HELLO), jamais 0 une fois connecté

// Montre non suivie (carte principale : « champ_refuse ») : son champ est déconnecté, et sa
// reconnexion refusée pendant REFUSE_MS pour laisser la place à la montre choisie dans la page.
#define REFUSE_MS 60000
static ble_addr_t s_refused;
static uint32_t s_refused_ms;
static bool s_refused_on;
#define s_connected g_ble_connected

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

// ---------- Bluetooth : service « étape » ----------

static const ble_uuid128_t SVC_UUID = BLE_UUID128_INIT(WS_SERVICE_UUID128);
static const ble_uuid128_t CHR_UUID = BLE_UUID128_INIT(WS_CHAR_UUID128);
static uint16_t s_chr_handle;
static const ble_uuid128_t AUTH_UUID = BLE_UUID128_INIT(WS_AUTH_UUID128);
static uint16_t s_auth_handle;

// Authentification de la connexion en cours (watchauth.h).
static uint8_t s_nonce[WS_NONCE_LEN];
static volatile bool s_authed;
static uint8_t s_auth_fails;
static bool s_refused_logged;
static uint16_t s_conn = 0xFFFF;

static uint32_t s_auth_block_until;   // après 5 codes faux : attente croissante, toutes connexions
static uint8_t s_auth_level;

// Une seule connexion à la fois : un appareil qui n'envoie rien d'utile prendrait la place de la montre.
// Muet depuis SILENT_MS, code montre toujours faux après TRIED_MS, ou plus aucune étape valide depuis STALE_MS (le
// champ en envoie une toutes les 5 s) : déconnecté.
#define SILENT_MS 30000
#define TRIED_MS 120000
#define STALE_MS 60000
enum { HEARD_NONE, HEARD_TRIED, HEARD_OK };
static volatile uint8_t s_heard;
static volatile uint32_t s_conn_ms;   // connexion, ou dernier échange valide (HEARD_OK)
static volatile uint8_t s_drop_logged;
static volatile bool s_ble_stopped;   // mise à jour : plus aucun appel au Bluetooth

static void drop_silent(uint32_t now)
{
    if (s_ble_stopped) return;
    uint16_t conn = s_conn;
    uint8_t h = s_heard;
    uint32_t t = s_conn_ms;
    int32_t el = (int32_t)(now - t);
    int32_t max = h == HEARD_OK ? STALE_MS : h == HEARD_TRIED ? TRIED_MS : SILENT_MS;
    if (!s_connected || conn == 0xFFFF || el < max) return;
    // La connexion a pu changer ou la montre se faire reconnaître entre-temps.
    if (!s_connected || s_conn != conn || s_heard != h || s_conn_ms != t) return;
    ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM);
    s_conn_ms = now;   // une seule demande
    // Il peut revenir en boucle : une ligne par motif, jusqu'à la prochaine montre acceptée.
    if (s_drop_logged != h + 1) app_event("Bluetooth : appareil %s, deconnecte", h == HEARD_TRIED ? "sans bon code montre" : "muet");
    s_drop_logged = (uint8_t)(h + 1);
}

bool relay_watch_authed(void) { return s_authed; }

// Code montre changé ou supprimé : la connexion en cours doit se réauthentifier.
void relay_watch_reauth(void)
{
    esp_fill_random(s_nonce, sizeof s_nonce);
    s_auth_fails = 0;
    s_refused_logged = false;
    s_authed = false;
    s_heard = HEARD_NONE;
    s_conn_ms = now_ms();
}

static int auth_access(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
        return os_mbuf_append(ctxt->om, s_nonce, sizeof s_nonce) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    if (ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return 0;
    uint8_t tag[WS_TAG_LEN];
    if (OS_MBUF_PKTLEN(ctxt->om) != WS_TAG_LEN) return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    os_mbuf_copydata(ctxt->om, 0, WS_TAG_LEN, tag);
    bool blocked = s_auth_block_until && (int32_t)(s_auth_block_until - now_ms()) > 0;
    if (!blocked) s_auth_block_until = 0;   // 0 : aucune attente (la différence signée se retourne après 25 jours)
    if (s_heard < HEARD_TRIED) s_heard = HEARD_TRIED;
    if (!watchauth_has_code() || (!blocked && watchauth_check(s_nonce, tag))) {
        if (!s_authed && watchauth_has_code()) app_event("Champ de donnees : code montre correct");
        s_authed = true;
        if (watchauth_has_code()) {
            s_conn_ms = now_ms();
            s_heard = HEARD_OK;
        }
        s_auth_level = 0;
        return 0;
    }
    esp_fill_random(s_nonce, sizeof s_nonce);   // nouveau défi à chaque essai
    if (blocked) return BLE_ATT_ERR_INSUFFICIENT_AUTHOR;   // attente en cours : pas d'essai
    if (++s_auth_fails >= 5) {
        // Contre les essais en série : 30 s, puis 1, 2, 4… min (16 max), même après reconnexion.
        uint32_t wait = 30000u << (s_auth_level < 5 ? s_auth_level : 5);
        if (s_auth_level < 5) s_auth_level++;
        s_auth_block_until = now_ms() + wait;
        if (!s_auth_block_until) s_auth_block_until = 1;
        app_event("Champ de donnees : 5 codes montre faux, deconnexion et attente %lu s", (unsigned long)(wait / 1000));
        ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM);
    } else {
        app_event("Champ de donnees : code montre faux");
    }
    return BLE_ATT_ERR_INSUFFICIENT_AUTHOR;
}
static int step_access(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    if (ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return 0;
    uint8_t b[WS_LEN + 4];
    uint16_t n = OS_MBUF_PKTLEN(ctxt->om);
    if (n != WS_LEN) return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    os_mbuf_copydata(ctxt->om, 0, n, b);
    if (watchauth_has_code() && !s_authed) {
        if (s_heard < HEARD_TRIED) s_heard = HEARD_TRIED;
        if (!s_refused_logged) {
            s_refused_logged = true;
            app_event("Etape refusee : saisissez le code montre dans les parametres du champ « Etape tapis »");
        }
        return BLE_ATT_ERR_INSUFFICIENT_AUTHOR;
    }
    ws_msg_t m;
    if (!ws_decode(b, n, &m)) {
        ESP_LOGW(TAG, "message invalide (CRC ou format)");
        return BLE_ATT_ERR_UNLIKELY;
    }
    s_conn_ms = now_ms();
    s_heard = HEARD_OK;
    s_drop_logged = 0;
    s_led_flash_ms = now_ms();
    mainlink_send_step(b, n);
    ESP_LOGI(TAG, "etape %u, chrono %u, type %u %u-%u -> carte principale", m.index, m.timer, m.cur.type, m.cur.lo,
             m.cur.hi);
    return 0;
}

// Identification de la montre (spécification d'essai, § 5.2) : même authentification que les étapes ;
// transmise telle quelle à la carte principale, qui la sale. Jamais affichée ni gardée en clair ici.
static const ble_uuid128_t IDENT_UUID = BLE_UUID128_INIT(WS_IDENT_UUID128);
static uint16_t s_ident_handle;

static int ident_access(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    if (ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return 0;
    uint8_t b[WS_LEN];
    if (OS_MBUF_PKTLEN(ctxt->om) != WS_LEN) return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    os_mbuf_copydata(ctxt->om, 0, WS_LEN, b);
    if (watchauth_has_code() && !s_authed) return BLE_ATT_ERR_INSUFFICIENT_AUTHOR;
    ws_ident_t m;
    if (!ws_ident_decode(b, WS_LEN, &m)) {
        ESP_LOGW(TAG, "identification invalide (CRC ou format)");
        return BLE_ATT_ERR_UNLIKELY;
    }
    char part[13], fw[8];
    ws_ident_part(&m, part);
    ws_ident_fw(&m, fw);
    app_event("Champ de donnees : montre %s, firmware %s", part[0] ? part : "inconnue", fw[0] ? fw : "inconnu");
    mainlink_send_ident(b, WS_LEN);
    return 0;
}

// État du boîtier pour le champ (tapis prêt, départ refusé) : lu toutes les quelques secondes, rien de secret.
static const ble_uuid128_t STATUS_UUID = BLE_UUID128_INIT(WS_STATUS_UUID128);
static uint16_t s_status_handle;

static int status_access(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    if (ctxt->op != BLE_GATT_ACCESS_OP_READ_CHR) return 0;
    uint8_t b[WS_STATUS_LEN];
    ws_status_encode(mainlink_watch_status(), b);
    return os_mbuf_append(ctxt->om, b, sizeof b) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static const struct ble_gatt_svc_def s_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &SVC_UUID.u,
        .characteristics = (struct ble_gatt_chr_def[]){
            {.uuid = &CHR_UUID.u, .access_cb = step_access,
             .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP, .val_handle = &s_chr_handle},
            {.uuid = &AUTH_UUID.u, .access_cb = auth_access,
             .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE, .val_handle = &s_auth_handle},
            {.uuid = &IDENT_UUID.u, .access_cb = ident_access, .flags = BLE_GATT_CHR_F_WRITE,
             .val_handle = &s_ident_handle},
            {.uuid = &STATUS_UUID.u, .access_cb = status_access, .flags = BLE_GATT_CHR_F_READ,
             .val_handle = &s_status_handle},
            {0},
        },
    },
    {0},
};

static int gap_cb(struct ble_gap_event *ev, void *arg);

static void adv_start(void)
{
    if (s_connected || s_ble_stopped) return;
    struct ble_hs_adv_fields f;
    memset(&f, 0, sizeof f);
    f.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    f.uuids128 = &SVC_UUID;
    f.num_uuids128 = 1;
    f.uuids128_is_complete = 1;
    ble_gap_adv_set_fields(&f);
    struct ble_hs_adv_fields r;
    memset(&r, 0, sizeof r);
    const char *name = ble_svc_gap_device_name();
    r.name = (const uint8_t *)name;
    r.name_len = (uint8_t)strlen(name);
    r.name_is_complete = 1;
    ble_gap_adv_rsp_set_fields(&r);
    struct ble_gap_adv_params p;
    memset(&p, 0, sizeof p);
    p.conn_mode = BLE_GAP_CONN_MODE_UND;
    p.disc_mode = BLE_GAP_DISC_MODE_GEN;
    p.itvl_min = 160;
    p.itvl_max = 320;
    int rc = ble_gap_adv_start(s_own_addr, NULL, BLE_HS_FOREVER, &p, gap_cb, NULL);
    if (rc != 0 && rc != BLE_HS_EALREADY) ESP_LOGE(TAG, "annonce impossible : %d", rc);
}

static int gap_cb(struct ble_gap_event *ev, void *arg)
{
    switch (ev->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (ev->connect.status == 0 && s_refused_on && app_now_ms() - s_refused_ms < REFUSE_MS) {
            struct ble_gap_conn_desc d;
            if (ble_gap_conn_find(ev->connect.conn_handle, &d) == 0 && !ble_addr_cmp(&d.peer_id_addr, &s_refused)) {
                ESP_LOGI(TAG, "champ de la montre non suivie refuse");
                ble_gap_terminate(ev->connect.conn_handle, BLE_ERR_REM_USER_CONN_TERM);
                return 0;   // l'annonce reprend à la déconnexion
            }
        }
        if (ev->connect.status == 0) {
            if (++g_ble_conn_seq == 0) g_ble_conn_seq = 1;
            esp_fill_random(s_nonce, sizeof s_nonce);
            s_authed = false;
            s_auth_fails = 0;
            s_refused_logged = false;
            s_heard = HEARD_NONE;
            s_conn_ms = now_ms();
            s_conn = ev->connect.conn_handle;
            s_connected = true;
            ESP_LOGI(TAG, "champ de donnees connecte");
        } else {
            adv_start();
        }
        return 0;
    case BLE_GAP_EVENT_DISCONNECT:
        s_connected = false;
        s_authed = false;
        s_conn = 0xFFFF;
        mainlink_forget_ident();
        ESP_LOGI(TAG, "champ de donnees deconnecte (raison %d)", ev->disconnect.reason);
        adv_start();
        return 0;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        adv_start();
        return 0;
    default:
        return 0;
    }
}

void relay_field_refuse(uint8_t seq)
{
    if (s_ble_stopped) return;
    uint16_t conn = s_conn;   // avant le n° : une connexion arrivée ensuite ne peut pas être prise pour celle-ci
    if (!s_connected || conn == 0xFFFF) return;
    if (seq && seq != g_ble_conn_seq) return;   // la montre visée est déjà partie
    struct ble_gap_conn_desc d;
    if (ble_gap_conn_find(conn, &d) == 0) {
        s_refused = d.peer_id_addr;
        s_refused_ms = app_now_ms();
        s_refused_on = true;
    }
    ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM);
    app_event("Champ d'une montre non suivie deconnecte (refuse 60 s)");
}

static void on_sync(void)
{
    ble_hs_util_ensure_addr(0);
    ble_hs_id_infer_auto(0, &s_own_addr);
    adv_start();
    ESP_LOGI(TAG, "annonce du service « etape »");
}

static void host_task(void *p)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static void ble_start(void)
{
    ESP_ERROR_CHECK(nimble_port_init());
    ble_hs_cfg.sync_cb = on_sync;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ESP_ERROR_CHECK(ble_gatts_count_cfg(s_svcs) == 0 ? ESP_OK : ESP_FAIL);
    ESP_ERROR_CHECK(ble_gatts_add_svcs(s_svcs) == 0 ? ESP_OK : ESP_FAIL);
    ble_svc_gap_device_name_set("TrotalinkStep");
    nimble_port_freertos_init(host_task);
}

// Mise à jour (page ou GitHub), appelé par quiet_begin : radio et mémoire libérées.
// Pour GitHub, le TLS reçoit des blocs de 16 Ko, à allouer d'un seul tenant à chaque bloc ; avec le Bluetooth en marche il ne restait que ~30 Ko libres et seul le 1er bloc de chaque
// connexion passait (v0.1.6 → v0.1.7). Le Bluetooth (service « étape ») est arrêté pour libérer sa
// mémoire ; le relais redémarre ensuite dans tous les cas.
void relay_ble_stop(void)
{
    if (s_ble_stopped) return;
    s_ble_stopped = true;
    uint16_t conn = s_conn;
    if (s_connected && conn != 0xFFFF) ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM);   // la montre le sait tout de suite
    vTaskDelay(pdMS_TO_TICKS(200));   // et led_task a fini un éventuel drop_silent
    if (nimble_port_stop() == 0) nimble_port_deinit();
    s_connected = false;
    s_authed = false;
    s_conn = 0xFFFF;
    mainlink_forget_ident();
}
// ---------- voyant et bouton ----------
// Voyant bleu (GPIO8, allumé à l'état bas) : éclat de 150 ms à chaque étape reçue de la montre,
// clignotement 10 Hz pendant une mise à jour, éteint sinon.
// Bouton BOOT (GPIO9) : appui court = configuration du Wi-Fi par Bluetooth (provision.h), voyant
// à 2 Hz ; tenu 10 s = efface le code d'accès et remet le mot de passe d'origine du point
// d'accès « Trotalink » (code oublié), voyant fixe 3 s pour confirmer.
#define LED_GPIO 8
#define BOOT_GPIO 9
#define RESET_HOLD_MS 10000

static void led_task(void *arg)
{
    uint32_t pressed_since = 0, confirm_until = 0;
    for (uint32_t n = 0;; n++) {
        uint32_t now = now_ms(), f = s_led_flash_ms;
        drop_silent(now);
        if (relay_updating()) {
            pressed_since = 0;   // rien ne change pendant une mise à jour
        } else if (gpio_get_level(BOOT_GPIO) == 0) {
            if (!pressed_since) pressed_since = now;
            else if (pressed_since != 1 && now - pressed_since > RESET_HOLD_MS) {
                pressed_since = 1;   // une seule fois par appui
                auth_reset();
                net_reset_ap_pass();
                confirm_until = now + 3000;
            }
        } else {
            if (pressed_since > 1 && now - pressed_since > 50 && now - pressed_since < 2000 && !g_provisioning) {
                const char *why = provision_can_start();
                if (why) {
                    app_event("Configuration Bluetooth : %s", why);
                    confirm_until = 0;
                } else {
                    provision_request();
                }
            }
            pressed_since = 0;
        }
        if (n % 20 == 0) jlog_tick();   // 1 fois par seconde
        bool busy = relay_updating();
        bool on = now < confirm_until ? true : busy ? (n & 1) : g_provisioning ? ((n / 5) & 1) : (f && now - f < 150);
        gpio_set_level(LED_GPIO, on ? 0 : 1);
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void app_main(void)
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        e = nvs_flash_init();
    }
    ESP_ERROR_CHECK(e);
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    jlog_start();
    app_event("Relais %u.%u demarre (%s)", RELAY_VERSION >> 8, RELAY_VERSION & 0xFF,
              esp_app_get_description()->version);

    gpio_config_t io = {.pin_bit_mask = 1ULL << LED_GPIO, .mode = GPIO_MODE_OUTPUT};
    gpio_config(&io);
    gpio_set_level(LED_GPIO, 1);
    gpio_config_t bt = {.pin_bit_mask = 1ULL << BOOT_GPIO, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    gpio_config(&bt);
    xTaskCreate(led_task, "led", 3072, NULL, 1, NULL);

    mainlink_start();   // même en configuration : valide une nouvelle image au 1er PING
    if (provision_pending()) provision_run();   // ne revient pas
    quiet_start_report();
    web_start();
    ble_start();
    ghu_start();
    vTaskDelay(pdMS_TO_TICKS(5000));
    ESP_LOGI(TAG, "memoire libre %u (plus grand bloc %u)", (unsigned)esp_get_free_heap_size(),
             (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}