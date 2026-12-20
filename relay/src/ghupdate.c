#include "ghupdate.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "app.h"
#include "esp_app_desc.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "bundle.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "net.h"
#include "nvs.h"
#include "esp_heap_caps.h"

// Dépôt GitHub : écrit par la CI dans src/release_config.h (non versionné). Sans lui, la
// fonction est désactivée (compilation locale).
#if __has_include("release_config.h")
#include "release_config.h"
#endif
#ifndef TL_GITHUB_REPO
#define TL_GITHUB_REPO ""
#endif

static const char *TAG = "github";
#define CHECK_EVERY_MS (12u * 3600u * 1000u)
#define CHECK_MIN_HEAP 34000u
#define RETRY_MS (10u * 60u * 1000u)   // après un échec : souvent un manque de mémoire passager

static volatile bool s_check_req, s_install_req;
static char s_state[64] = "jamais verifie";
static char s_latest[32];
static bool s_avail;

static void set_state(const char *s)
{
    app_lock();
    snprintf(s_state, sizeof s_state, "%s", s);
    for (char *p = s_state; *p; p++)   // mis tel quel dans le JSON de l'état
        if (*p == '"' || *p == '\\' || (unsigned char)*p < 0x20) *p = ' ';
    app_unlock();
}

// "v1.2.3" (ou "1.2.3", "v1.2.3-4-gabc") -> 1002003 ; 0 si illisible.
static long ver_num(const char *v)
{
    int a = 0, b = 0, c = 0;
    if (*v == 'v') v++;
    if (sscanf(v, "%d.%d.%d", &a, &b, &c) < 2) return 0;
    return a * 1000000L + b * 1000L + c;
}

// Début de la réponse (max - 1 octets au plus) dans *out, à libérer. Réservé seulement une fois connecté : la
// vérification du certificat prend presque toute la mémoire libre (mesuré le 2026-12-20 : 112 octets restants).
static esp_err_t http_get(const char *url, char **out, int max, int *status)
{
    esp_http_client_config_t c = {
        .url = url,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = 15000,
        .buffer_size = 2048,
    };
    esp_http_client_handle_t h = esp_http_client_init(&c);
    if (!h) return ESP_ERR_NO_MEM;
    esp_http_client_set_header(h, "User-Agent", "Trotalink");
    esp_http_client_set_header(h, "Accept", "application/vnd.github+json");
    esp_err_t e = esp_http_client_open(h, 0);
    if (e == ESP_OK) {
        esp_http_client_fetch_headers(h);
        int st = *status = esp_http_client_get_status_code(h), got = 0, n;
        if (st != 200) {
            ESP_LOGW(TAG, "HTTP %d", st);
            e = ESP_FAIL;
        } else if (!(*out = malloc(max))) {
            e = ESP_ERR_NO_MEM;
        } else {
            while (got < max - 1 && (n = esp_http_client_read(h, *out + got, max - 1 - got)) > 0) got += n;
            (*out)[got] = 0;
        }
    }
    esp_http_client_cleanup(h);
    return e;
}

static bool check(void)
{
    if (!TL_GITHUB_REPO[0]) {
        set_state("depot GitHub non configure (version locale)");
        return true;
    }
    if (!net_home_connected()) {
        set_state("Wi-Fi de la maison necessaire");
        return false;
    }
    set_state("verification...");
    // Seul « tag_name » est lu : il est dans les 2 premiers Ko de la réponse (une dizaine de Ko
    // avec la liste des fichiers). 4 Ko suffisent, sans cJSON : l'ancienne version prenait 24 Ko
    // plus l'arbre JSON, refusés quand le TLS occupe déjà le tas, et restait sur « verification... ».
    const int max = 4096;
    char *buf = NULL;
    int st = 0;
    esp_err_t e = ESP_FAIL;
    for (int k = 0; k < 3; k++) {   // sans réponse : souvent un manque de mémoire passager (page ouverte, Wi-Fi chargé)
        if (k) vTaskDelay(pdMS_TO_TICKS(4000));
        e = http_get("https://api.github.com/repos/" TL_GITHUB_REPO "/releases/latest", &buf, max, &st);
        if (e == ESP_OK || st > 0) break;
    }
    char tag[32] = "";
    const char *p = e == ESP_OK && buf ? strstr(buf, "\"tag_name\"") : NULL;
    if (p && (p = strchr(p + 10, '"')) != NULL) {
        p++;
        size_t n = 0;
        while (p[n] && p[n] != '"' && n < sizeof tag - 1) n++;
        if (p[n] == '"') {
            memcpy(tag, p, n);
            tag[n] = 0;
        }
    }
    free(buf);
    if (!tag[0]) {
        char m[80], why[32];
        if (st > 0 && st != 200) snprintf(why, sizeof why, "HTTP %d", st);
        else snprintf(why, sizeof why, "%s", e == ESP_OK ? "reponse illisible" : esp_err_to_name(e));
        snprintf(m, sizeof m, "GitHub injoignable (%s, %u octets libres)", why, (unsigned)esp_get_free_heap_size());
        set_state(m);
        app_event("Verification GitHub : %s", m);
        return false;
    }
    const char *cur = esp_app_get_description()->version;
    long vl = ver_num(tag), vc = ver_num(cur);
    app_lock();
    snprintf(s_latest, sizeof s_latest, "%s", tag);
    s_avail = vl > 0 && (vc == 0 || vl > vc);
    snprintf(s_state, sizeof s_state, "%s", s_avail ? "nouvelle version disponible" : "a jour");
    app_unlock();
    app_event("Verification GitHub faite (memoire au plus bas depuis le demarrage : %u octets)",
              (unsigned)esp_get_minimum_free_heap_size());
    if (s_avail) app_event("Nouvelle version sur GitHub : %s (installee : %s)", tag, cur);
    return true;
}

// Lecture du paquet avec reprise : si le flux s'interrompt (coupure, pause pendant l'écriture en
// flash), la connexion est rouverte sur l'adresse finale avec « Range: bytes=<reçu>- » (GitHub et
// son CDN l'acceptent), 5 fois au plus. Échec v0.1.2 → v0.1.3 : « reception interrompue » 2,7 s
// après le début de l'effacement de la flash du relais.
typedef struct {
    esp_http_client_handle_t h;
    char *url;          // adresse finale (après les redirections)
    uint32_t got;       // octets déjà rendus
    uint32_t total;     // taille annoncée (Content-Length de la 1re réponse), 0 si inconnue
    int retries;
    int last_err;       // dernier code de lecture <= 0, pour le message d'échec
    int last_status;
    bool dead;          // reprise refusée : ne pas lire cette réponse (page d'erreur, ou fichier repris du début)
} dl_t;

// Adresse de redirection lue telle quelle dans l'en-tête « Location » (avec sa partie « ?… » :
// la signature d'accès de GitHub). esp_http_client_get_url() la perdait (v0.1.4).
static char *s_location;

static esp_err_t dl_event(esp_http_client_event_t *e)
{
    if (e->event_id == HTTP_EVENT_ON_HEADER && e->header_key && e->header_value &&
        !strcasecmp(e->header_key, "Location")) {
        free(s_location);
        s_location = strdup(e->header_value);
    }
    return ESP_OK;
}

static esp_http_client_handle_t dl_client(const char *url)
{
    esp_http_client_config_t hc = {
        .url = url,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = 20000,
        .buffer_size = 4096,
        .buffer_size_tx = 1536,   // l'adresse de redirection de GitHub fait ~920 caractères
        .disable_auto_redirect = true,
        .event_handler = dl_event,
    };
    esp_http_client_handle_t h = esp_http_client_init(&hc);
    if (h) esp_http_client_set_header(h, "User-Agent", "Trotalink");
    return h;
}

static bool dl_resume(dl_t *d)
{
    if (d->h) esp_http_client_cleanup(d->h);
    d->h = dl_client(d->url);
    if (!d->h) return false;
    char range[40];
    snprintf(range, sizeof range, "bytes=%lu-", (unsigned long)d->got);
    esp_http_client_set_header(d->h, "Range", range);
    if (esp_http_client_open(d->h, 0) != ESP_OK) return false;
    esp_http_client_fetch_headers(d->h);
    d->last_status = esp_http_client_get_status_code(d->h);
    return d->last_status == 206 || (d->last_status == 200 && d->got == 0);
}

static int http_read(void *ctx, uint8_t *buf, int max)
{
    dl_t *d = ctx;
    for (;;) {
        if (!d->dead) {
            int n = esp_http_client_read(d->h, (char *)buf, max);
            if (n > 0) {
                d->got += (uint32_t)n;
                d->retries = 0;
                return n;
            }
            d->last_err = n;
            if (d->total && d->got >= d->total) return 0;   // fin normale
        }
        if (++d->retries > 5) return -1;
        app_event("Telechargement interrompu a %lu octets (code %d) : reprise", (unsigned long)d->got, d->last_err);
        vTaskDelay(pdMS_TO_TICKS(1000));
        d->dead = !dl_resume(d);
    }
}

// Télécharge le paquet de la release et l'installe au fil de l'eau (rien n'est stocké en entier).
static void install(void)
{
    char tag[32];
    app_lock();
    snprintf(tag, sizeof tag, "%s", s_latest);
    bool avail = s_avail;
    app_unlock();
    // Avant d'arrêter le Bluetooth : pas pendant une course (le suivi de la montre serait coupé).
    const char *no = avail ? bundle_can_update() : "pas de nouvelle version connue";
    if (no) {
        set_state(no);
        app_event("Installation depuis GitHub refusee : %s", no);
        bundle_release();
        return;
    }
    char url[200];
    snprintf(url, sizeof url, "https://github.com/" TL_GITHUB_REPO "/releases/download/%s/trotalink-%s.bin", tag, tag);
    app_event("Installation de %s depuis GitHub", tag);
    set_state("telechargement...");
    // Mémoire pour le TLS : arrêt du Bluetooth (voir relay_ble_stop) ; redémarrage dans tous les cas.
    unsigned free0 = (unsigned)esp_get_free_heap_size();
    relay_ble_stop();
    vTaskDelay(pdMS_TO_TICKS(500));
    app_event("Bluetooth arrete pour la mise a jour : %u -> %u octets libres (plus grand bloc %u)", free0,
              (unsigned)esp_get_free_heap_size(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));    dl_t d = {0};
    const char *err = NULL;
    bool restart = false;
    // Suit les redirections (github.com -> release-assets.githubusercontent.com) à la main : chaque
    // adresse a son propre client, rien ne reste du corps de la réponse précédente.
    static char why_open[96];
    d.url = strdup(url);
    for (int i = 0; i < 6 && !err; i++) {
        free(s_location);
        s_location = NULL;
        esp_err_t oe = ESP_FAIL;
        for (int k = 0; k < 3; k++) {   // ouverture réessayée : TLS parfois refusé faute de mémoire
            d.h = dl_client(d.url);
            oe = d.h ? esp_http_client_open(d.h, 0) : ESP_ERR_NO_MEM;
            if (oe == ESP_OK) break;
            if (d.h) esp_http_client_cleanup(d.h);
            d.h = NULL;
            vTaskDelay(pdMS_TO_TICKS(2000));
        }
        if (oe != ESP_OK) {
            snprintf(why_open, sizeof why_open, "%s injoignable (%s, %u octets libres)",
                     i ? "serveur des fichiers GitHub" : "github.com", esp_err_to_name(oe),
                     (unsigned)esp_get_free_heap_size());
            err = why_open;
            break;
        }
        int64_t len = esp_http_client_fetch_headers(d.h);
        int st = esp_http_client_get_status_code(d.h);
        d.last_status = st;
        if (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) {
            if (!s_location || strncmp(s_location, "https://", 8)) {
                err = "redirection GitHub illisible";
                break;
            }
            free(d.url);
            d.url = s_location;   // adresse complète, avec sa partie « ?… »
            s_location = NULL;
            esp_http_client_cleanup(d.h);
            d.h = NULL;
            continue;
        }
        if (st != 200) {
            snprintf(why_open, sizeof why_open, "fichier absent de la release (HTTP %d, etape %d)", st, i + 1);
            err = why_open;
        } else {
            d.total = len > 0 ? (uint32_t)len : 0;
        }
        break;
    }
    free(s_location);
    s_location = NULL;
    if (!err && !d.h) err = "trop de redirections";
    if (!err) err = bundle_install(http_read, &d, &restart);
    if (d.h) esp_http_client_cleanup(d.h);
    free(d.url);
    if (err) {
        static char why[96];
        if (!strncmp(err, "reception", 9) || !strncmp(err, "ce fichier", 10)) {
            snprintf(why, sizeof why, "%.40s (%lu/%lu octets, code %d, HTTP %d)", err, (unsigned long)d.got,
                     (unsigned long)d.total, d.last_err, d.last_status);
            err = why;
        }
        set_state(err);
        app_event_long("Mise a jour GitHub echouee :", err);
        // Le Bluetooth est arrêté : redémarrage, la cause est gardée en NVS et redite au démarrage.
        nvs_handle_t nh;
        if (nvs_open("ghu", NVS_READWRITE, &nh) == ESP_OK) {
            nvs_set_str(nh, "err", err);
            nvs_commit(nh);
            nvs_close(nh);
        }
        vTaskDelay(pdMS_TO_TICKS(3000));
        esp_restart();
    }
    // Redémarrage même si l'image du relais est la même : le Bluetooth a été arrêté.
    (void)restart;
    set_state("installee, redemarrage");
    vTaskDelay(pdMS_TO_TICKS(1500));
    esp_restart();
}
// La tâche n'existe que le temps d'une vérification ou d'une installation : ses 6 Ko de pile
// (TLS) ne sont pris qu'à ce moment-là. Un minuteur la relance toutes les 12 h.
static volatile bool s_running;
static uint32_t s_last_check_ms, s_wait_ms = CHECK_EVERY_MS;
static bool s_checked_once;

static bool kick(void);

static void task(void *arg)
{
    while (s_check_req || s_install_req) {
        if (s_check_req) {
            s_check_req = false;
            if (net_home_connected()) {
                s_checked_once = true;
                s_last_check_ms = app_now_ms();
            }
            s_wait_ms = check() ? CHECK_EVERY_MS : RETRY_MS;
        }
        if (s_install_req) {
            s_install_req = false;
            install();
        }
    }
    s_running = false;
    // Demande arrivée juste avant la ligne précédente ; sans mémoire pour elle, la réservation est rendue.
    if ((s_check_req || s_install_req) && !kick() && s_install_req) {
        s_install_req = false;
        bundle_release();
    }
    vTaskDelete(NULL);
}

static bool kick(void)
{
    app_lock();
    bool run = s_running;
    s_running = true;
    app_unlock();
    if (run) return true;
    if (xTaskCreate(task, "github", 8192, NULL, 2, NULL) != pdPASS) {   // + vérification RSA (fwsign)
        s_running = false;
        set_state("memoire insuffisante, reessayer plus tard");
        return false;
    }
    return true;
}

// Toutes les 10 s : première vérification dès que le Wi-Fi de la maison est là, puis toutes les 12 h.
static void timer_cb(TimerHandle_t t)
{
    if (!net_home_connected() || s_running) return;
    const uint32_t now = app_now_ms();
    if (now < 60000 || (s_checked_once && now - s_last_check_ms <= s_wait_ms)) return;
    // Pas pendant que la montre est là : le TLS prend presque toute la mémoire.
    if (relay_watch_authed()) return;
    // Point d'accès encore allumé (première minute, téléphone connecté) : il manque ~6 Ko. On attend, 10 min au plus.
    static uint32_t s_low_ms;
    if (esp_get_free_heap_size() < CHECK_MIN_HEAP) {
        if (!s_low_ms) s_low_ms = now;
        if (now - s_low_ms < 10u * 60u * 1000u) return;
    }
    s_low_ms = 0;
    s_check_req = true;
    kick();
}

void ghu_start(void)
{
    nvs_handle_t nh;
    if (nvs_open("ghu", NVS_READWRITE, &nh) == ESP_OK) {
        static char m[256];   // motif complet (~200 caractères au plus)
        size_t n = sizeof m;
        esp_err_t ge = nvs_get_str(nh, "err", m, &n);
        if (ge == ESP_OK) {
            char s[64];
            snprintf(s, sizeof s, "echec : %.50s", m);
            set_state(s);
            app_event_long("Mise a jour GitHub echouee avant le redemarrage :", m);
        }
        if (ge != ESP_ERR_NVS_NOT_FOUND) {
            nvs_erase_key(nh, "err");
            nvs_commit(nh);
        }
        nvs_close(nh);
    }
    TimerHandle_t t = xTimerCreate("github", pdMS_TO_TICKS(10000), pdTRUE, NULL, timer_cb);
    if (t) xTimerStart(t, 0);
}

void ghu_request_check(void)
{
    s_check_req = true;
    kick();
}
const char *ghu_request_install(void)
{
    app_lock();
    bool avail = s_avail;
    app_unlock();
    if (!avail) return "pas de nouvelle version connue (verifier d'abord)";
    const char *no = bundle_can_update();   // tout de suite, pour le dire à la page
    if (no) return no;
    if (!bundle_reserve()) return "une mise a jour est deja en cours";
    s_install_req = true;
    if (!kick()) {
        s_install_req = false;
        bundle_release();
        return "memoire insuffisante, reessayer plus tard";
    }
    return NULL;
}

size_t ghu_status_json(char *out, size_t n)
{
    app_lock();
    size_t k = (size_t)snprintf(out, n, "{\"repo\":\"%s\",\"state\":\"%s\",\"latest\":\"%s\",\"avail\":%d}", TL_GITHUB_REPO,
                                s_state, s_latest, s_avail);
    app_unlock();
    return k;
}
