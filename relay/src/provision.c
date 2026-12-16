#include "provision.h"
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "mainlink.h"
#include "net.h"
#include "network_provisioning/manager.h"
#include "network_provisioning/scheme_ble.h"
#include "nvs.h"
#include "bundle.h"
#include "uartlink.h"

static const char *TAG = "config-ble";
#define NS "prov"
#define SERVICE_NAME "PROV_Trotalink"
#define WINDOW_REQUESTED_MS (5 * 60 * 1000)
#define WINDOW_FIRST_BOOT_MS (3 * 60 * 1000)

volatile bool g_provisioning;

#define EV_SUCCESS BIT0
#define EV_END BIT1
static EventGroupHandle_t s_ev;
static char s_ssid[33], s_pass[65];
static uint32_t s_window_ms;
// Résultat gardé en NVS et écrit au journal au démarrage suivant (la page est coupée pendant la
// configuration) : 0 rien reçu, 1 réseau reçu sans connexion, 2 mot de passe refusé, 3 réseau
// introuvable, 4 connecté et enregistré.
enum { RES_NOTHING, RES_NO_CONN, RES_AUTH, RES_NOT_FOUND, RES_OK };
static volatile uint8_t s_res, s_reason;   // s_reason : dernier motif de déconnexion Wi-Fi (wifi_err_reason_t)
#define CONN_ATTEMPTS 5                     // sinon un motif inconnu fait réessayer sans fin (app bloquée)

static int get_flag(const char *key)
{
    nvs_handle_t h;
    uint8_t v = 0;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) return -1;
    esp_err_t e = nvs_get_u8(h, key, &v);
    nvs_close(h);
    return e == ESP_OK ? v : -1;
}

static void set_flag(const char *key, uint8_t v)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_u8(h, key, v);
    nvs_commit(h);
    nvs_close(h);
}

static void report_last(void)
{
    int r = get_flag("res");
    if (r < 0) return;
    int why = get_flag("rsn");
    static const char *const T[] = {"rien recu de l'app", "reseau recu, connexion impossible",
                                    "mot de passe du Wi-Fi refuse", "reseau introuvable", "reseau enregistre"};
    if (r > RES_OK) r = RES_NOTHING;
    if (r != RES_OK && r != RES_NOTHING && why > 0)
        app_event("Configuration Bluetooth : %s (motif Wi-Fi %d)", T[r], why);
    else
        app_event("Configuration Bluetooth : %s", T[r]);
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) == ESP_OK) {
        nvs_erase_key(h, "res");
        nvs_erase_key(h, "rsn");
        nvs_commit(h);
        nvs_close(h);
    }
}

bool provision_pending(void)
{
    report_last();
    if (get_flag("req") == 1) {
        s_window_ms = WINDOW_REQUESTED_MS;
        return true;
    }
    if (get_flag("auto") < 0 && !net_home_configured()) {
        // Premier démarrage : la carte principale a quelques secondes pour se signaler ; si elle
        // commande la bande, pas de configuration cette fois (la page et le STOP restent).
        for (int i = 0; i < 30 && !mainlink_present(); i++) vTaskDelay(pdMS_TO_TICKS(100));
        const char *why = provision_can_start();
        if (why) {
            app_event("Configuration Bluetooth du 1er demarrage reportee : %s", why);
            return false;
        }
        s_window_ms = WINDOW_FIRST_BOOT_MS;
        return true;
    }
    return false;
}

const char *provision_can_start(void)
{
    char r[160];
    // Carte principale absente : elle ne commande pas la bande, rien ne s'y oppose.
    if (!mainlink_present()) return NULL;
    if (bundle_busy() || uartlink_ota_sending() || uartlink_ota_receiving()) return "refuse : mise a jour en cours";
    if (!mainlink_call("/api/can_update", "", r, sizeof r, 3000)) return "refuse : la carte principale ne repond pas";
    if (!strstr(r, "\"ok\":true")) return "refuse : la bande tourne ou une seance est en cours";
    return NULL;
}

void provision_request(void)
{
    set_flag("req", 1);
    esp_restart();
}

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        s_reason = ((const wifi_event_sta_disconnected_t *)data)->reason;
        ESP_LOGW(TAG, "Wi-Fi : deconnecte, motif %u", s_reason);
        return;
    }
    if (base != NETWORK_PROV_EVENT) return;
    switch (id) {
    case NETWORK_PROV_WIFI_CRED_RECV: {
        const wifi_sta_config_t *c = data;
        snprintf(s_ssid, sizeof s_ssid, "%.*s", (int)sizeof c->ssid, (const char *)c->ssid);
        snprintf(s_pass, sizeof s_pass, "%.*s", (int)sizeof c->password, (const char *)c->password);
        ESP_LOGI(TAG, "reseau recu : %s", s_ssid);
        if (s_res != RES_OK) s_res = RES_NO_CONN;
        break;
    }
    case NETWORK_PROV_WIFI_CRED_FAIL: {
        // Le composant rapporte « erreur d'authentification » aussi pour les motifs qu'il ne connaît
        // pas (vu : motif 2, authentification expirée) : classer d'après le motif Wi-Fi lui-même.
        uint8_t r = s_reason;
        s_res = (r == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || r == WIFI_REASON_AUTH_FAIL ||
                 r == WIFI_REASON_HANDSHAKE_TIMEOUT || r == WIFI_REASON_MIC_FAILURE) ? RES_AUTH
              : (r == WIFI_REASON_NO_AP_FOUND) ? RES_NOT_FOUND : RES_NO_CONN;
        ESP_LOGW(TAG, "connexion a %s impossible (motif %u) : nouvel essai possible depuis l'app", s_ssid, s_reason);
        network_prov_mgr_reset_wifi_sm_state_on_failure();
        break;
    }
    case NETWORK_PROV_WIFI_CRED_SUCCESS:
        ESP_LOGI(TAG, "connecte a %s : enregistre", s_ssid);
        net_save_home(s_ssid, s_pass);
        s_res = RES_OK;
        xEventGroupSetBits(s_ev, EV_SUCCESS);
        break;
    case NETWORK_PROV_END:
        xEventGroupSetBits(s_ev, EV_END);
        break;
    default:
        break;
    }
}

void provision_run(void)
{
    // Effacer la demande tout de suite : un plantage ne doit pas bloquer le relais dans ce mode.
    set_flag("req", 0);
    set_flag("auto", 1);
    g_provisioning = true;
    s_ev = xEventGroupCreate();
    char pop[65];
    net_ap_pass(pop, sizeof pop);   // code de possession = mot de passe du point d'accès

    ESP_ERROR_CHECK(esp_netif_init());
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    esp_event_handler_register(NETWORK_PROV_EVENT, ESP_EVENT_ANY_ID, on_event, NULL);
    esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, on_event, NULL);
    network_prov_mgr_config_t mc = {
        .scheme = network_prov_scheme_ble,
        .scheme_event_handler = NETWORK_PROV_EVENT_HANDLER_NONE,   // on redémarre ensuite
        // Sans limite, un motif de déconnexion autre que « mot de passe » ou « réseau introuvable »
        // fait réessayer sans fin : l'app reste sur « Confirming Wi-Fi connection » jusqu'à la fin
        // du délai (vu le 2026-12-16). Après CONN_ATTEMPTS échecs, l'app reçoit l'échec.
        .network_prov_wifi_conn_cfg = {.wifi_conn_attempts = CONN_ATTEMPTS},
    };
    ESP_ERROR_CHECK(network_prov_mgr_init(mc));
    esp_err_t e = network_prov_mgr_start_provisioning(NETWORK_PROV_SECURITY_1, (const void *)pop, SERVICE_NAME, NULL);
    if (e != ESP_OK) {
        ESP_LOGE(TAG, "demarrage impossible (%s)", esp_err_to_name(e));
    } else {
        // Le gestionnaire vient de démarrer le Wi-Fi à pleine puissance. Comme net.c : 8,5 dBm au plus,
        // l'antenne de la Super Mini supportant mal la pleine puissance. Sans cette limite, la box ne
        // répondait jamais à la demande d'authentification (motif 2, console du relais, 2026-12-16 ;
        // ni le Bluetooth ni la configuration Wi-Fi n'y étaient pour rien).
        esp_wifi_set_max_tx_power(34);
        ESP_LOGW(TAG, "app « ESP BLE Provisioning » : appareil %s, code = mot de passe du point d'acces (%u min)",
                 SERVICE_NAME, (unsigned)(s_window_ms / 60000));
        EventBits_t b = xEventGroupWaitBits(s_ev, EV_SUCCESS, pdFALSE, pdFALSE, pdMS_TO_TICKS(s_window_ms));
        // Laisser l'app lire le résultat (« connecté ») avant de couper.
        if (b & EV_SUCCESS) xEventGroupWaitBits(s_ev, EV_END, pdFALSE, pdFALSE, pdMS_TO_TICKS(15000));
        else ESP_LOGW(TAG, "fin du delai sans configuration");
    }
    set_flag("res", s_res);          // écrit au journal au prochain démarrage
    set_flag("rsn", s_reason);
    network_prov_mgr_stop_provisioning();
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_wifi_restore();   // le gestionnaire écrit dans la NVS du Wi-Fi ; nos identifiants sont ailleurs
    esp_restart();
}
