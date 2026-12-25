#include "net.h"
#include "auth.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "jlog.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mdns.h"
#include "nvs.h"
#include "wifi_config.h"

static const char *TAG = "net";
#define NS "wifi"
#define HOSTNAME "trotalink"
#define AP_OFF_AFTER_MS 60000      // Wi-Fi maison connecté et point d'accès inutilisé
#define AP_ON_AFTER_MS 20000       // Wi-Fi maison perdu
#define RETRY_MS 10000

static esp_netif_t *s_ap, *s_sta;
static char s_ssid[33], s_pass[65], s_ap_pass[65];
static volatile bool s_sta_up;
static volatile uint32_t s_sta_change_ms;
static volatile bool s_ap_on;
static volatile int s_last_reason;
static char s_ip[16];
static volatile bool s_scanning;
static volatile bool s_quiet, s_quiet_home;   // mise à jour en cours, par le Wi-Fi maison

static void load(void)
{
    snprintf(s_ap_pass, sizeof s_ap_pass, "%s", WIFI_AP_PASS);
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) return;
    size_t n = sizeof s_ssid;
    if (nvs_get_str(h, "ssid", s_ssid, &n) != ESP_OK) s_ssid[0] = 0;
    n = sizeof s_pass;
    if (nvs_get_str(h, "pass", s_pass, &n) != ESP_OK) s_pass[0] = 0;
    n = sizeof s_ap_pass;
    if (nvs_get_str(h, "appass", s_ap_pass, &n) != ESP_OK) snprintf(s_ap_pass, sizeof s_ap_pass, "%s", WIFI_AP_PASS);
    nvs_close(h);
}

static void save_str(const char *key, const char *v)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return;
    if (v && *v) nvs_set_str(h, key, v);
    else nvs_erase_key(h, key);
    nvs_commit(h);
    nvs_close(h);
}

// Copie bornée vers un champ de wifi_config_t (sans terminateur s'il est plein, comme l'attend l'IDF).
static void cpy(uint8_t *dst, size_t n, const char *src)
{
    size_t k = strlen(src);
    memset(dst, 0, n);
    memcpy(dst, src, k < n ? k : n);
}

static void apply_ap_config(void)
{
    wifi_config_t wc = {0};
    cpy(wc.ap.ssid, sizeof wc.ap.ssid, WIFI_AP_SSID);
    wc.ap.ssid_len = (uint8_t)strlen(WIFI_AP_SSID);
    cpy(wc.ap.password, sizeof wc.ap.password, s_ap_pass);
    wc.ap.channel = 1;
    wc.ap.max_connection = 4;
    wc.ap.authmode = WIFI_AUTH_WPA2_PSK;
    wc.ap.pmf_cfg.capable = true;
    esp_wifi_set_config(WIFI_IF_AP, &wc);
}

static void apply_sta_config(void)
{
    wifi_config_t wc = {0};
    cpy(wc.sta.ssid, sizeof wc.sta.ssid, s_ssid);
    cpy(wc.sta.password, sizeof wc.sta.password, s_pass);
    wc.sta.threshold.authmode = s_pass[0] ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;
    wc.sta.pmf_cfg.capable = true;
    esp_wifi_set_config(WIFI_IF_STA, &wc);
}

static void set_mode(bool ap, bool sta)
{
    wifi_mode_t m = ap && sta ? WIFI_MODE_APSTA : ap ? WIFI_MODE_AP : WIFI_MODE_STA;
    wifi_mode_t cur;
    if (esp_wifi_get_mode(&cur) == ESP_OK && cur == m) return;
    esp_wifi_set_mode(m);
    if (ap) apply_ap_config();
    if (sta) apply_sta_config();
    if (ap != s_ap_on) {
        s_ap_on = ap;
        app_event(ap ? "Point d'acces Trotalink allume" : "Point d'acces eteint (Wi-Fi maison connecte)");
    }
}

static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *d = data;
        s_last_reason = d->reason;
        if (s_sta_up) app_event("Wi-Fi maison perdu (raison %d)", d->reason);
        s_sta_up = false;
        s_sta_change_ms = app_now_ms();
        s_ip[0] = 0;
        jlog_sta_up(false);
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *e = data;
        snprintf(s_ip, sizeof s_ip, IPSTR, IP2STR(&e->ip_info.ip));
        s_sta_up = true;
        s_sta_change_ms = app_now_ms();
        jlog_sta_up(true);
        app_event("Wi-Fi maison connecte : http://%s ou http://" HOSTNAME ".local", s_ip);
    }
}

static void task(void *arg)
{
    uint32_t last_try = 0;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        if (s_scanning) continue;
        uint32_t now = app_now_ms();
        if (s_quiet) {   // seul changement permis : retrouver le réseau par lequel arrive la mise à jour
            if (s_quiet_home && !s_sta_up && now - last_try > RETRY_MS) {
                last_try = now;
                esp_wifi_connect();
            }
            continue;
        }
        bool home = s_ssid[0] != 0;
        if (!home) {
            set_mode(true, false);
            continue;
        }
        if (s_sta_up) {
            wifi_sta_list_t l;
            int clients = (s_ap_on && esp_wifi_ap_get_sta_list(&l) == ESP_OK) ? l.num : 0;
            // Sans code d'accès, les commandes ne passent que par le point d'accès (web.c) : il reste
            // allumé (sinon, après une configuration par Bluetooth, plus rien ne serait commandable).
            if (s_ap_on && clients == 0 && auth_has_code() && now - s_sta_change_ms > AP_OFF_AFTER_MS)
                set_mode(false, true);
        } else {
            if (!s_ap_on && now - s_sta_change_ms > AP_ON_AFTER_MS) set_mode(true, true);
            if (now - last_try > RETRY_MS) {
                last_try = now;
                esp_wifi_connect();
            }
        }
    }
}

void net_quiet(bool via_ap, bool internet)
{
    s_quiet_home = !via_ap || internet;
    s_quiet = true;
    if (!via_ap) {
        if (s_ap_on && s_sta_up) set_mode(false, true);   // passe par le Wi-Fi maison : point d'accès inutile
    } else if (!internet && s_ssid[0]) {
        esp_wifi_disconnect();   // passe par le point d'accès : Wi-Fi maison (ou ses essais) inutile
    }
}

void net_start(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    s_ap = esp_netif_create_default_wifi_ap();
    s_sta = esp_netif_create_default_wifi_sta();
    esp_netif_set_hostname(s_sta, HOSTNAME);
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    esp_wifi_set_storage(WIFI_STORAGE_RAM);   // nos identifiants sont dans notre propre NVS
    esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, on_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL);
    load();
    bool home = s_ssid[0] != 0;
    // Au démarrage, le point d'accès est toujours allumé : on peut joindre la carte même si le
    // Wi-Fi maison a changé. Il s'éteint ensuite si le Wi-Fi maison marche.
    ESP_ERROR_CHECK(esp_wifi_set_mode(home ? WIFI_MODE_APSTA : WIFI_MODE_AP));
    apply_ap_config();
    if (home) apply_sta_config();
    s_ap_on = true;
    ESP_ERROR_CHECK(esp_wifi_start());
    // Super Mini : l'antenne de la carte supporte mal la pleine puissance ; 8,5 dBm.
    esp_wifi_set_max_tx_power(34);
    if (home) esp_wifi_connect();
    s_sta_change_ms = app_now_ms();
    if (mdns_init() == ESP_OK) {
        mdns_hostname_set(HOSTNAME);
        mdns_instance_name_set("Trotalink");
        mdns_service_add(NULL, "_http", "_tcp", 80, NULL, 0);
    }
    ESP_LOGI(TAG, "point d'acces « %s » : http://192.168.4.1%s%s", WIFI_AP_SSID, home ? " ; Wi-Fi maison : " : "",
             home ? s_ssid : "");
    xTaskCreate(task, "net", 3072, NULL, 2, NULL);
}

const char *net_check_home(const char *ssid, const char *pass)
{
    if (strlen(ssid) > 32) return "nom de reseau trop long";
    if (strlen(pass) > 64 || (pass[0] && strlen(pass) < 8)) return "mot de passe Wi-Fi : 8 a 64 caracteres";
    return NULL;
}

const char *net_set_home(const char *ssid, const char *pass)
{
    const char *err = net_check_home(ssid, pass);
    if (err) return err;
    snprintf(s_ssid, sizeof s_ssid, "%s", ssid);
    snprintf(s_pass, sizeof s_pass, "%s", pass);
    save_str("ssid", s_ssid);
    save_str("pass", s_pass);
    s_sta_up = false;
    s_sta_change_ms = app_now_ms();
    if (s_ssid[0]) {
        esp_wifi_disconnect();
        set_mode(true, true);   // garder le point d'accès pendant l'essai
        apply_sta_config();
        esp_wifi_connect();
        app_event("Wi-Fi maison : connexion a %s", s_ssid);
    } else {
        esp_wifi_disconnect();
        set_mode(true, false);
        app_event("Wi-Fi maison oublie");
    }
    return NULL;
}

const char *net_check_ap_pass(const char *pass)
{
    size_t n = strlen(pass);
    if (n < 8 || n > 63) return "mot de passe du point d'acces : 8 a 63 caracteres";
    if (!strcmp(pass, WIFI_AP_PASS)) return "choisissez un autre mot de passe que celui d'origine";
    return NULL;
}

const char *net_set_ap_pass(const char *pass)
{
    const char *err = net_check_ap_pass(pass);
    if (err) return err;
    snprintf(s_ap_pass, sizeof s_ap_pass, "%s", pass);
    save_str("appass", s_ap_pass);
    if (s_ap_on) apply_ap_config();   // les appareils connectés devront saisir le nouveau mot de passe
    app_event("Mot de passe du point d'acces change");
    return NULL;
}

// Bouton BOOT du relais tenu 10 s : retour au mot de passe d'origine du point d'accès.
void net_reset_ap_pass(void)
{
    snprintf(s_ap_pass, sizeof s_ap_pass, "%s", WIFI_AP_PASS);
    save_str("appass", NULL);
    set_mode(true, s_ssid[0] != 0);   // point d'accès rallumé…
    apply_ap_config();                // …avec le mot de passe d'origine
    app_event("Point d'acces : mot de passe d'origine et rallume");
}

bool net_home_connected(void) { return s_sta_up; }

bool net_ap_default(void) { return strcmp(s_ap_pass, WIFI_AP_PASS) == 0; }

// Pour la configuration par Bluetooth (le Wi-Fi n'est pas démarré par net_start).
bool net_home_configured(void)
{
    load();
    return s_ssid[0] != 0;
}

void net_ap_pass(char *out, size_t n)
{
    load();
    snprintf(out, n, "%s", s_ap_pass);
}

void net_home(char *ssid, size_t sn, char *pass, size_t pn)
{
    snprintf(ssid, sn, "%s", s_ssid);
    snprintf(pass, pn, "%s", s_pass);
}

void net_save_home(const char *ssid, const char *pass)
{
    save_str("ssid", ssid);
    save_str("pass", pass);
}

static void jesc(char *out, size_t n, const char *s)
{
    size_t k = 0;
    for (; *s && k + 7 < n; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') {
            out[k++] = '\\';
            out[k++] = (char)c;
        } else if (c < 0x20) {
            k += (size_t)snprintf(out + k, n - k, "\\u%04x", c);
        } else {
            out[k++] = (char)c;
        }
    }
    out[k] = 0;
}

size_t net_status_json(char *out, size_t n)
{
    char ssid[80];
    jesc(ssid, sizeof ssid, s_ssid);
    int rssi = 0;
    wifi_ap_record_t ap;
    if (s_sta_up && esp_wifi_sta_get_ap_info(&ap) == ESP_OK) rssi = ap.rssi;
    // apdef : mot de passe d'origine du point d'accès, commun à toutes les cartes d'une même version
    // (il se lit dans le fichier publié) : la page demande de le changer.
    bool apdef = strcmp(s_ap_pass, WIFI_AP_PASS) == 0;
    return (size_t)snprintf(out, n, "{\"home\":\"%s\",\"sta\":%d,\"ip\":\"%s\",\"rssi\":%d,\"ap\":%d,\"reason\":%d,\"apdef\":%d}",
                            ssid, s_sta_up, s_ip, rssi, s_ap_on, s_last_reason, apdef);
}

size_t net_scan_json(char *out, size_t n)
{
    s_scanning = true;
    wifi_mode_t m;
    esp_wifi_get_mode(&m);
    if (m == WIFI_MODE_AP) esp_wifi_set_mode(WIFI_MODE_APSTA);
    wifi_scan_config_t sc = {0};
    size_t k = (size_t)snprintf(out, n, "[");
    if (esp_wifi_scan_start(&sc, true) == ESP_OK) {
        uint16_t num = 20;
        wifi_ap_record_t *recs = malloc(num * sizeof *recs);
        if (!recs) {
            num = 0;
            esp_wifi_clear_ap_list();   // sinon la liste reste en mémoire dans le pilote
        } else if (esp_wifi_scan_get_ap_records(&num, recs) != ESP_OK) {
            num = 0;   // recs pas rempli
            esp_wifi_clear_ap_list();
        }
        for (int i = 0; i < num && k + 100 < n; i++) {
            char e[80];
            if (!recs[i].ssid[0]) continue;
            jesc(e, sizeof e, (const char *)recs[i].ssid);
            k += (size_t)snprintf(out + k, n - k, "%s[\"%s\",%d,%d]", k > 1 ? "," : "", e, recs[i].rssi,
                                  recs[i].authmode != WIFI_AUTH_OPEN);
        }
        free(recs);
    }
    if (m == WIFI_MODE_AP) esp_wifi_set_mode(WIFI_MODE_AP);
    s_scanning = false;
    k += (size_t)snprintf(out + k, n - k, "]");
    return k;
}
