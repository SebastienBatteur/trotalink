// Relais : page web et API JSON. Les actions sur la bande sont exécutées par la carte principale
// (mainlink.c) ; Wi-Fi : net.c ; code d'accès : auth.c ; mises à jour : bundle.c, ghupdate.c.
#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "app.h"
#include "esp_app_desc.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "web.h"
#include "auth.h"
#include "net.h"
#include "ghupdate.h"
#include "bundle.h"
#include "jlog.h"
#include "mainlink.h"
#include "captive.h"
#include "provision.h"
#include "quiet.h"
#include "watchauth.h"
#include "lwip/sockets.h"
#include "nvs.h"
#include "pageauth.h"
#include "sha256.h"


// Page dans les quatre langues, compressée (gzip) : produite par tools/langues.py avant la compilation.
#define PAGE_LANG(l) \
    extern const char page_##l##_start[] asm("_binary_index_" #l "_html_gz_start"); \
    extern const char page_##l##_end[] asm("_binary_index_" #l "_html_gz_end")
PAGE_LANG(fr);
PAGE_LANG(en);
PAGE_LANG(nl);
PAGE_LANG(de);
static const struct {
    char code[3];
    const char *start, *end;
} PAGES[] = {{"fr", page_fr_start, page_fr_end}, {"en", page_en_start, page_en_end},
             {"nl", page_nl_start, page_nl_end}, {"de", page_de_start, page_de_end}};

// ---------- utilitaires ----------

static esp_err_t send_json(httpd_req_t *r, const char *s)
{
    httpd_resp_set_type(r, "application/json");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    return httpd_resp_sendstr(r, s);
}

static esp_err_t send_result(httpd_req_t *r, bool ok, const char *msg)
{
    char b[200];
    char esc[160];
    int k = 0;
    for (const char *p = msg ? msg : ""; *p && k < (int)sizeof esc - 2; p++) {
        if (*p == '"' || *p == '\\') esc[k++] = '\\';
        esc[k++] = *p;
    }
    esc[k] = 0;
    snprintf(b, sizeof b, "{\"ok\":%s,\"msg\":\"%s\"}", ok ? "true" : "false", esc);
    return send_json(r, b);
}

// Empreinte du corps annoncée par une requête signée (X-Body) : read_body la vérifie. Vide : rien
// à vérifier (pas de code d'accès, ou commande libre). Le serveur traite une requête à la fois.
static char s_body_want[2 * 32 + 2];

// Lit tout le corps (texte court) ; retourne la longueur ou -1 (trop long, coupé, ou différent de
// celui qui a été signé).
#define BODY_MS 8000
static int read_body(httpd_req_t *r, char *buf, int max)
{
    int total = r->content_len;
    if (total >= max) return -1;
    int got = 0;
    uint32_t t0 = app_now_ms();
    while (got < total) {
        int n = httpd_req_recv(r, buf + got, total - got);
        // Le serveur n'a qu'une tâche : un envoi au compte-gouttes ne doit pas retarder un STOP.
        if (n <= 0 || app_now_ms() - t0 > BODY_MS) return -1;
        got += n;
    }
    buf[got] = 0;
    if (s_body_want[0]) {
        uint8_t d[32];
        char hx[65];
        tl_sha256(buf, (size_t)got, d);
        for (int i = 0; i < 32; i++) sprintf(hx + 2 * i, "%02x", d[i]);
        if (strcmp(s_body_want, got ? hx : "-")) return -1;
    }
    return got;
}

// ---------- protections ----------
// - Hôte : seulement une adresse IPv4, « trotalink » ou l'ancien nom « tapisbridge », seul ou dans un
//   domaine privé (pa_host_ok) (contre le « DNS rebinding » : une page web quelconque ne peut pas se
//   faire passer pour la carte).
// - POST : en-tête X-TL obligatoire (contre les requêtes forgées par un autre site, un navigateur
//   n'ajoute pas d'en-tête personnalisé sans autorisation de la carte).
// - Code d'accès (s'il est défini) : ce qui fait bouger la bande, les réglages, le Wi-Fi et les
//   mises à jour, signé par la clé de l'appareil (X-Dev, X-Ctr, X-Body, X-Mac : pageauth.h) :
//   une commande capturée sur le réseau ne peut être ni rejouée ni modifiée. STOP et lecture de
//   l'état restent toujours libres.
// - Mot de passe d'origine du point d'accès (public) : toutes ces commandes sont refusées tant
//   qu'il n'est pas changé (G_APPASS : son changement, seule exception).
// - Restauration d'une sauvegarde (G_RESTORE) : comme G_APPASS (permise avec le mot de passe
//   d'origine, pour remettre d'abord celui de la sauvegarde).
typedef enum { G_READ, G_POST, G_AUTH, G_NEED_CODE, G_APPASS, G_RESTORE } guard_t;

static bool host_ok(httpd_req_t *r)
{
    char h[64];
    // Absent ou trop long : refusé aussi (un navigateur l'envoie toujours).
    return httpd_req_get_hdr_value_str(r, "Host", h, sizeof h) == ESP_OK && pa_host_ok(h);
}

static void hdr(httpd_req_t *r, const char *name, char *out, size_t n)
{
    if (httpd_req_get_hdr_value_str(r, name, out, n) != ESP_OK) out[0] = 0;
}

// Appareil annoncé (X-Dev) connu : seulement pour l'affichage, l'identifiant n'est pas secret.
static bool dev_known(httpd_req_t *r)
{
    char d[AUTH_DEV_HEX + 2];
    hdr(r, "X-Dev", d, sizeof d);
    return d[0] && auth_device_known(d);
}

static bool deny(httpd_req_t *r, const char *status, const char *body)
{
    httpd_resp_set_status(r, status);
    httpd_resp_set_type(r, "application/json");
    httpd_resp_sendstr(r, body);
    return false;
}

// Commande signée par un appareil autorisé ? Sinon répond (401) et retourne false.
static bool signed_ok(httpd_req_t *r)
{
    char dev[AUTH_DEV_HEX + 2], ctr[24], body[2 * 32 + 2], mac[2 * 32 + 2];
    hdr(r, "X-Dev", dev, sizeof dev);
    hdr(r, "X-Ctr", ctr, sizeof ctr);
    hdr(r, "X-Body", body, sizeof body);
    hdr(r, "X-Mac", mac, sizeof mac);
    uint64_t last = 0;
    int rc = auth_check(r->method == HTTP_GET ? "GET" : "POST", r->uri, dev, ctr, body, mac, &last);
    if (rc == 0) {
        snprintf(s_body_want, sizeof s_body_want, "%s", body);
        return true;
    }
    if (rc == -2) {
        // Compteur déjà vu (requête rejouée, ou horloge de l'appareil en retard) : la page
        // repart au-dessus du dernier accepté et renvoie sa commande une fois.
        char b[96];
        snprintf(b, sizeof b, "{\"ok\":false,\"auth\":1,\"ctr\":\"%llu\",\"msg\":\"requete deja vue\"}",
                 (unsigned long long)last);
        return deny(r, "401 Unauthorized", b);
    }
    return deny(r, "401 Unauthorized", "{\"ok\":false,\"auth\":1,\"msg\":\"code requis\"}");
}

// Champ secret d'une commande : chiffré par la clé de l'appareil (x_<nom>) quand un code existe,
// en clair sinon (point d'accès seulement, protégé par son mot de passe).
static bool secret_field(const char *body, const char *key, char *out, size_t n);

// La requête arrive-t-elle par le point d'accès (192.168.4.1) plutôt que par le Wi-Fi maison ?
static bool via_ap(httpd_req_t *r)
{
    struct sockaddr_storage a;
    socklen_t l = sizeof a;
    if (getsockname(httpd_req_to_sockfd(r), (struct sockaddr *)&a, &l) != 0) return false;
    const uint8_t *ip;
    if (a.ss_family == AF_INET) ip = (const uint8_t *)&((struct sockaddr_in *)&a)->sin_addr.s_addr;
    else ip = ((struct sockaddr_in6 *)&a)->sin6_addr.s6_addr + 12;   // IPv4 dans IPv6
    return ip[0] == 192 && ip[1] == 168 && ip[2] == 4 && ip[3] == 1;   // adresse du point d'accès
}

// Portail captif : une adresse étrangère (test de connexion du téléphone, ou site quelconque
// résolu par notre DNS) est renvoyée vers la page, sans rien servir d'autre.
static esp_err_t redirect_home(httpd_req_t *r)
{
    httpd_resp_set_status(r, "302 Found");
    httpd_resp_set_hdr(r, "Location", via_ap(r) ? "http://192.168.4.1/" : "http://trotalink.local/");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    return httpd_resp_send(r, NULL, 0);
}

// En-têtes de sécurité de toutes les réponses : pas d'affichage dans un cadre d'un autre site
// (clics détournés), type de contenu respecté, adresse de la page jamais transmise ailleurs.
// La page elle-même (h_index) ajoute sa politique de contenu.
static void sec_headers(httpd_req_t *r)
{
    httpd_resp_set_hdr(r, "X-Frame-Options", "DENY");
    httpd_resp_set_hdr(r, "X-Content-Type-Options", "nosniff");
    httpd_resp_set_hdr(r, "Referrer-Policy", "no-referrer");
}

// Appareil au bout de la connexion : adresse IPv4 et port.
static bool sock_peer(int fd, uint8_t ip[4], uint16_t *port)
{
    struct sockaddr_storage a;
    socklen_t l = sizeof a;
    if (getpeername(fd, (struct sockaddr *)&a, &l) != 0) return false;
    if (a.ss_family == AF_INET) {
        const struct sockaddr_in *s = (const struct sockaddr_in *)&a;
        memcpy(ip, &s->sin_addr.s_addr, 4);
        *port = ntohs(s->sin_port);
    } else {
        const struct sockaddr_in6 *s = (const struct sockaddr_in6 *)&a;
        memcpy(ip, s->sin6_addr.s6_addr + 12, 4);   // IPv4 dans IPv6
        *port = ntohs(s->sin6_port);
    }
    return true;
}

#define MAX_CLIENTS 4
static httpd_handle_t s_srv;

static uint8_t s_keep_ip[4];
static uint16_t s_keep_port;

// Dans la tâche du serveur : elle seule ferme et accepte les connexions, un descripteur ne change donc pas de main
// entre la vérification et la coupure.
static void drop_others(void *arg)
{
    int fds[MAX_CLIENTS];
    size_t n = MAX_CLIENTS;
    if (!s_srv || httpd_get_client_list(s_srv, &n, fds) != ESP_OK) return;
    for (size_t i = 0; i < n; i++) {
        uint8_t pi[4];
        uint16_t pp;
        if (sock_peer(fds[i], pi, &pp) && !memcmp(pi, s_keep_ip, 4) && (!s_keep_port || pp == s_keep_port)) continue;
        // Demandes déjà reçues lues et jetées (elles gardaient des tampons Wi-Fi), puis connexion coupée.
        char tmp[128];
        while (recv(fds[i], tmp, sizeof tmp, MSG_DONTWAIT) > 0) {
        }
        shutdown(fds[i], SHUT_RDWR);
    }
}

void web_drop_others(const uint8_t ip[4], uint16_t port)
{
    if (!s_srv) return;
    memcpy(s_keep_ip, ip, 4);
    s_keep_port = port;
    if (port) drop_others(NULL);   // envoi par la page : on est déjà dans la tâche du serveur
    else if (httpd_queue_work(s_srv, drop_others, NULL) != ESP_OK) app_event("Connexions des autres appareils gardees");
}

// Retient l'appareil qui lance une mise à jour, le seul écouté ensuite (quiet.h).
static bool set_update_peer(httpd_req_t *r, bool upload)
{
    uint8_t ip[4];
    uint16_t port;
    if (!sock_peer(httpd_req_to_sockfd(r), ip, &port)) return false;
    quiet_set_peer(ip, upload ? port : 0, via_ap(r));
    return true;
}

static bool guard(httpd_req_t *r, guard_t g)
{
    s_body_want[0] = 0;
    auth_req_reset();
    sec_headers(r);
    if (!host_ok(r)) {
        if (r->method == HTTP_GET) {
            redirect_home(r);
            return false;
        }
        return deny(r, "403 Forbidden", "{\"ok\":false,\"msg\":\"adresse refusee\"}");
    }
    if (g == G_READ) return true;
    if (r->method == HTTP_POST && httpd_req_get_hdr_value_len(r, "X-TL") == 0)
        return deny(r, "403 Forbidden", "{\"ok\":false,\"msg\":\"requete refusee\"}");
    // Mise à jour en cours : rien ne change (réglages, codes, séances, Wi-Fi…). STOP reste libre.
    if (relay_updating() && strcmp(r->uri, "/api/stop"))
        return deny(r, "409 Conflict", "{\"ok\":false,\"msg\":\"mise a jour en cours\"}");
    if (g == G_POST) return true;
    bool has = auth_has_code();
    // Sans code, les commandes ne sont libres que sur le point d'accès (protégé par son mot de
    // passe). Sur le Wi-Fi maison (configuré par Bluetooth, par exemple), il faut d'abord un code.
    if (!has && (g == G_NEED_CODE || !via_ap(r)))
        return deny(r, "403 Forbidden", "{\"ok\":false,\"nocode\":1,\"msg\":\"choisissez d'abord un code d'acces (Reglages)\"}");
    if (has && !signed_ok(r)) return false;
    if (g != G_APPASS && g != G_RESTORE && net_ap_default())
        return deny(r, "403 Forbidden",
                    "{\"ok\":false,\"apdef\":1,\"msg\":\"changez d'abord le mot de passe d'origine du point d'acces (Reglages)\"}");
    return true;
}

static esp_err_t on_404(httpd_req_t *r, httpd_err_code_t e)
{
    sec_headers(r);
    if (r->method == HTTP_GET) return redirect_home(r);
    httpd_resp_send_err(r, HTTPD_404_NOT_FOUND, NULL);
    return ESP_FAIL;
}
// Valeur d'un champ de formulaire (application/x-www-form-urlencoded), décodée.
static bool form_get(const char *body, const char *key, char *out, size_t n)
{
    char raw[256];
    if (httpd_query_key_value(body, key, raw, sizeof raw) != ESP_OK) return false;
    size_t k = 0;
    for (const char *p = raw; *p && k + 1 < n; p++) {
        if (*p == '+') out[k++] = ' ';
        else if (*p == '%' && p[1] && p[2]) {
            char hx[3] = {p[1], p[2], 0};
            out[k++] = (char)strtol(hx, NULL, 16);
            p += 2;
        } else out[k++] = *p;
    }
    out[k] = 0;
    return true;
}

static bool secret_field(const char *body, const char *key, char *out, size_t n)
{
    char xk[24], hx[2 * 72 + 2];
    snprintf(xk, sizeof xk, "x_%s", key);
    if (form_get(body, xk, hx, sizeof hx)) return auth_req_decrypt(key, hx, out, n);
    // En clair : seulement sans code (sur le point d'accès, voir guard).
    return !auth_has_code() && form_get(body, key, out, n);
}

static void json_str(char *out, size_t n, const char *s)
{
    size_t k = 0;
    for (; *s && k + 2 < n; s++) {
        if (*s == '"' || *s == '\\') out[k++] = '\\';
        out[k++] = (*s >= 0x20) ? *s : ' ';
    }
    out[k] = 0;
}



// ---------- pages ----------

static int page_lang(const char *s)
{
    for (int i = 0; i < (int)(sizeof PAGES / sizeof PAGES[0]); i++)
        if (!strncasecmp(s, PAGES[i].code, 2) && !isalpha((unsigned char)s[2])) return i;
    return -1;
}

// Langue de la page : choix fait dans les réglages (cookie tl_lang), sinon langue préférée du navigateur
// (poids « q ») ; aucune des quatre : anglais ; navigateur muet : français.
static int choose_lang(httpd_req_t *r)
{
    char v[128] = "";
    size_t n = sizeof v;
    if (httpd_req_get_cookie_val(r, "tl_lang", v, &n) == ESP_OK) {
        int i = page_lang(v);
        if (i >= 0) return i;
    }
    v[0] = 0;
    httpd_req_get_hdr_value_str(r, "Accept-Language", v, sizeof v);   // tronqué si trop long : le début suffit
    if (!v[0]) return 0;
    const char *codes[sizeof PAGES / sizeof PAGES[0]];
    const int n_codes = (int)(sizeof codes / sizeof codes[0]);
    for (int i = 0; i < n_codes; i++) codes[i] = PAGES[i].code;
    const int i = pa_lang(v, codes, n_codes);
    return i >= 0 ? i : 1;
}

static esp_err_t h_index(httpd_req_t *r)
{
    if (!guard(r, G_READ)) return ESP_OK;
    // Rien d'autre que la carte : ni script, ni style, ni requête vers un autre site (le code
    // d'accès et les clés de session restent dans la page). Scripts et styles de la page en ligne.
    httpd_resp_set_hdr(r, "Content-Security-Policy",
                       "default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; "
                       "img-src 'self' data: blob: http://trotalink.local; connect-src 'self'; media-src data:; object-src 'none'; base-uri 'none'; "
                       "form-action 'self'; frame-ancestors 'none'");
    httpd_resp_set_hdr(r, "Cache-Control", "no-cache");
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Content-Encoding", "gzip");
    httpd_resp_set_hdr(r, "Vary", "Accept-Language, Cookie");
    int i = choose_lang(r);
    return httpd_resp_send(r, PAGES[i].start, PAGES[i].end - PAGES[i].start);
}

// Gros tampons des pages : le serveur HTTP n'a qu'une tâche et traite les requêtes une par une.
static union {
    char state[3328];
    struct {
        hist_point_t pts[200];
        char b[200 * 28 + 64];
    } hist;
    char log[40 * 110 + 16];
    char text[4608];
    char scan[2048];
} s_u;

// État de la carte principale (s'il est frais) complété par celui du relais.
static esp_err_t h_state(httpd_req_t *r)
{
    if (!guard(r, G_READ)) return ESP_OK;
    // Heure du téléphone (?now=, s depuis 1970) : seulement pour dater le journal, si Internet ne l'a pas donnée.
    char q[48], v[16];
    if (httpd_req_get_url_query_str(r, q, sizeof q) == ESP_OK && httpd_query_key_value(q, "now", v, sizeof v) == ESP_OK)
        jlog_page_time((uint32_t)strtoul(v, NULL, 10));
    char *const b = s_u.state;
    const size_t bn = sizeof s_u.state;
    size_t n = mainlink_state(b, bn - 1100, 3000);
    if (n) n--;   // retire la '}' finale de l'état de la carte principale
    else n = (size_t)snprintf(b, bn, "{\"main\":0");   // carte principale injoignable
    static char last[192], upd[200];   // motif complet d'un refus de mise à jour (une seule tâche : httpd)
    char evt[200], fw[40], mver[33] = "";
    uint8_t sha[8];
    mainlink_main_image(sha, mver, sizeof mver);
    app_last_event(last, sizeof last);
    json_str(evt, sizeof evt, last);
    json_str(fw, sizeof fw, esp_app_get_description()->version);
    bundle_status(last, sizeof last);
    json_str(upd, sizeof upd, last);
    n += (size_t)snprintf(b + n, bn - n,
                          ",\"rfw\":\"%s\",\"mlink\":%d,\"evt\":\"%s\",\"evs\":%lu,\"upd\":\"%s\",\"ubusy\":%d,"
                          "\"code\":%d,\"auth\":%d,\"wcode\":%d,\"wconn\":%d,\"wauth\":%d,\"net\":",
                          fw, mainlink_present(), evt, (unsigned long)app_event_seq(), upd, bundle_busy(),
                          auth_has_code(), dev_known(r), watchauth_has_code(), g_ble_connected, relay_watch_authed());
    n += net_status_json(b + n, bn - n - 2);
    n += (size_t)snprintf(b + n, bn - n, ",\"gh\":");
    n += ghu_status_json(b + n, bn - n - 2);
    snprintf(b + n, bn - n, "}");
    return send_json(r, b);
}

static esp_err_t h_hist(httpd_req_t *r)
{
    if (!guard(r, G_READ)) return ESP_OK;
    hist_point_t *const pts = s_u.hist.pts;
    char *const b = s_u.hist.b;
    const size_t bn = sizeof s_u.hist.b;
    char q[32], v[16];
    uint32_t from = 0;
    if (httpd_req_get_url_query_str(r, q, sizeof q) == ESP_OK && httpd_query_key_value(q, "from", v, sizeof v) == ESP_OK)
        from = (uint32_t)strtoul(v, NULL, 10);
    uint32_t next;
    app_lock();
    int n = history_get(from, pts, 200, &next);
    app_unlock();
    int k = snprintf(b, bn, "{\"next\":%lu,\"p\":[", (unsigned long)next);
    for (int i = 0; i < n; i++)
        k += snprintf(b + k, bn - (size_t)k, "%s[%lu,%u,%u,%u]", i ? "," : "", (unsigned long)pts[i].t_s,
                      pts[i].belt_cs, pts[i].target_cs, pts[i].hr);
    // Fourchettes de FC : seulement s'il y a la place pour toutes (22 caractères au plus chacune). Une réponse pleine de
    // points (page qui charge l'historique) n'en a pas : la page les reçoit avec les derniers points.
    k += snprintf(b + k, bn - (size_t)k, "]");
    app_lock();
    const hist_goal_t *goal;
    int ng = history_goals(&goal);
    if ((size_t)k + (size_t)ng * 22 + 16 < bn) {
        k += snprintf(b + k, bn - (size_t)k, ",\"c\":[");
        for (int i = 0; i < ng; i++)
            k += snprintf(b + k, bn - (size_t)k, "%s[%lu,%u,%u]", i ? "," : "", (unsigned long)goal[i].t_s, goal[i].lo, goal[i].hi);
        k += snprintf(b + k, bn - (size_t)k, "]");
    }
    app_unlock();
    snprintf(b + k, bn - (size_t)k, "}");
    return send_json(r, b);
}

// Journal des séances : liste (sans paramètre) ou séances choisies (?seg=3,5). Données d'entraînement (FC) : code
// d'accès comme pour une commande (G_AUTH), pas en lecture libre comme les 40 dernières lignes.
static esp_err_t h_journal(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    // Au plus 16 séances et 79 caractères par demande (la page découpe) : une demande plus longue est refusée, jamais
    // prise pour une demande de liste.
    char q[96], v[80];
    esp_err_t e = httpd_req_get_url_query_str(r, q, sizeof q);
    if (e == ESP_ERR_NOT_FOUND) return jlog_send_list(r);
    if (e == ESP_OK) e = httpd_query_key_value(q, "seg", v, sizeof v);
    if (e == ESP_ERR_NOT_FOUND) return jlog_send_list(r);
    if (e != ESP_OK) {
        httpd_resp_set_status(r, "400 Bad Request");
        return httpd_resp_sendstr(r, "trop de seances demandees");
    }
    return jlog_send_segments(r, v);
}

static esp_err_t h_log(httpd_req_t *r)
{
    if (!guard(r, G_READ)) return ESP_OK;
    app_log_json(s_u.log, sizeof s_u.log);
    return send_json(r, s_u.log);
}

// ---------- actions exécutées par la carte principale ----------

static esp_err_t forward(httpd_req_t *r, const char *path, const char *body)
{
    char res[200];
    if (!mainlink_call(path, body, res, sizeof res, 3000))
        return send_result(r, false, "carte principale injoignable : utilisez le STOP de la console");
    return send_json(r, res);
}

static esp_err_t h_stop(httpd_req_t *r)
{
    if (!guard(r, G_POST)) return ESP_OK;
    return forward(r, "/api/stop", "");
}

static esp_err_t h_session(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    if (read_body(r, s_u.text, 4096) < 0) return send_result(r, false, "seance trop longue");
    return forward(r, "/api/session", s_u.text);
}

static esp_err_t h_resume(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    return forward(r, "/api/resume", "");
}

static esp_err_t h_follow(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    char q[16] = "", v[4] = "1";
    if (httpd_req_get_url_query_str(r, q, sizeof q) == ESP_OK) httpd_query_key_value(q, "on", v, sizeof v);
    return forward(r, "/api/follow", v[0] == '0' ? "0" : "1");
}

static esp_err_t h_settings(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    char body[160];
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    return forward(r, "/api/settings", body);
}

// ---------- parcours (inclinaison d'après un GPX / TCX) ----------
// La page envoie « name=…&step=…&g=… » ; la carte principale garde le profil (NVS) et le relais
// garde le texte tel quel pour le redonner à la page (profil dessiné sur tout appareil).

#define CRS_NS "course"

static esp_err_t h_course_get(httpd_req_t *r)
{
    if (!guard(r, G_READ)) return ESP_OK;
    size_t n = sizeof s_u.text - 1;
    nvs_handle_t h;
    s_u.text[0] = 0;
    if (nvs_open(CRS_NS, NVS_READONLY, &h) == ESP_OK) {
        if (nvs_get_str(h, "body", s_u.text, &n) != ESP_OK) s_u.text[0] = 0;
        nvs_close(h);
    }
    httpd_resp_set_type(r, "text/plain");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    return httpd_resp_sendstr(r, s_u.text);
}

static esp_err_t h_course(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    if (read_body(r, s_u.text, 4096) < 0) return send_result(r, false, "parcours trop long");
    char res[200];
    if (!mainlink_call("/api/course", s_u.text, res, sizeof res, 5000))
        return send_result(r, false, "carte principale injoignable");
    if (strstr(res, "\"ok\":true")) {
        nvs_handle_t h;
        if (nvs_open(CRS_NS, NVS_READWRITE, &h) == ESP_OK) {
            if (s_u.text[0]) nvs_set_str(h, "body", s_u.text);
            else nvs_erase_key(h, "body");
            nvs_commit(h);
            nvs_close(h);
        }
    }
    return send_json(r, res);
}

static esp_err_t h_course_set(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    char body[160];
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    return forward(r, "/api/course_set", body);
}

// ---------- essai du matériel (carte principale : moteur ; page : textes, réponses, rapport) ----------

static esp_err_t h_essai_get(httpd_req_t *r)
{
    if (!guard(r, G_READ)) return ESP_OK;
    if (!mainlink_essai(s_u.text, sizeof s_u.text)) snprintf(s_u.text, sizeof s_u.text, "{\"rev\":0,\"st\":\"aucun\"}");
    return send_json(r, s_u.text);
}

// ---------- profils par montre ----------

static esp_err_t h_profiles_get(httpd_req_t *r)
{
    if (!guard(r, G_READ)) return ESP_OK;
    if (!mainlink_profiles(s_u.text, sizeof s_u.text)) snprintf(s_u.text, sizeof s_u.text, "{\"rev\":0,\"l\":[]}");
    return send_json(r, s_u.text);
}

// op=edit|unlearn|del|lock : limite et montre suivie, donc code d'accès comme les réglages.
static esp_err_t h_profile(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    char body[300];
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    return forward(r, "/api/profile", body);
}

// start, answer, skip, resume, abort, ping : la bande peut bouger, donc code d'accès (sauf sur le
// point d'accès sans code). L'abandon passe aussi : le STOP de la page reste libre de toute façon.
static esp_err_t h_essai(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    char body[160];
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    return forward(r, "/api/essai", body);
}

// ---------- mise à jour par un fichier envoyé depuis la page ----------

typedef struct {
    httpd_req_t *r;
    int left;
    uint32_t t0;
} upload_t;
#define UPLOAD_MS 600000   // envoi complet d'un paquet, transfert vers la carte principale compris (~2 min)

static int upload_read(void *ctx, uint8_t *buf, int max)
{
    upload_t *u = ctx;
    if (u->left <= 0) return 0;
    if (app_now_ms() - u->t0 > UPLOAD_MS) return -1;
    for (int tries = 0; tries < 4; tries++) {
        int n = httpd_req_recv(u->r, (char *)buf, max < u->left ? max : u->left);
        if (n > 0) {
            u->left -= n;
            return n;
        }
        if (n != HTTPD_SOCK_ERR_TIMEOUT) break;
    }
    return -1;
}

static esp_err_t h_ota(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    upload_t u = {r, r->content_len, app_now_ms()};
    bool restart = false;
    if (!set_update_peer(r, true)) return send_result(r, false, "requete invalide");
    bool mine = bundle_reserve();
    const char *err = mine ? bundle_install(upload_read, &u, &restart) : "une mise a jour est deja en cours";
    // Dès que le silence a commencé (Bluetooth arrêté), on redémarre toujours : réussite, échec, ou déjà à jour.
    bool reboot = mine && quiet_on();
    if (mine && !reboot) bundle_release();   // sinon gardée jusqu'au redémarrage
    if (err) {
        // Vider le reste de l'envoi pour que le navigateur reçoive la réponse.
        char tmp[256];
        while (u.left > 0 && upload_read(&u, (uint8_t *)tmp, sizeof tmp) > 0) {
        }
        send_result(r, false, err);
        if (reboot) quiet_restart(err, 1500);
        return ESP_OK;
    }
    send_result(r, true, "installe : le relais redemarre");
    quiet_restart(NULL, 1000);
    return ESP_OK;
}
// ---------- code d'accès et Wi-Fi ----------

// Identifiant du nouvel appareil ; sa clé, la page la calcule elle-même (elle ne circule pas).
static esp_err_t send_dev(httpd_req_t *r, const char *dev)
{
    char b[96];
    snprintf(b, sizeof b, "{\"ok\":true,\"msg\":\"appareil autorise\",\"dev\":\"%s\"}", dev);
    return send_json(r, b);
}

// Défi pour la connexion et le changement de code : le code ne passe jamais sur le réseau.
static esp_err_t h_challenge(httpd_req_t *r)
{
    if (!guard(r, G_READ)) return ESP_OK;
    char b[200];
    auth_challenge_json(b, sizeof b);
    return send_json(r, b);
}

static esp_err_t h_login(httpd_req_t *r)
{
    if (!guard(r, G_POST)) return ESP_OK;
    char body[240], nonce[40] = "", resp[72] = "", name[32] = "";
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    form_get(body, "nonce", nonce, sizeof nonce);
    form_get(body, "resp", resp, sizeof resp);
    form_get(body, "name", name, sizeof name);
    char dev[AUTH_DEV_HEX + 1];
    uint32_t wait = 0;
    int rc = auth_login(nonce, resp, name, dev, &wait);
    if (rc == 0) return send_dev(r, dev);
    if (rc == -2) {
        char m[64];
        snprintf(m, sizeof m, "trop d'essais : attendre %lu s", (unsigned long)wait);
        return send_result(r, false, m);
    }
    return send_result(r, false, rc == -3 ? "defi perime : recommencer" : "code faux");
}

static esp_err_t h_code(httpd_req_t *r)
{
    if (!guard(r, G_POST)) return ESP_OK;   // l'ancien code est vérifié par auth_set_code
    char body[360], nonce[40] = "", hn[72] = "", enc[72] = "", mac[72] = "", name[32] = "";
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    if (!auth_has_code()) {
        // Premier code : sa clé passe en clair, donc seulement sur le point d'accès, et une fois
        // son mot de passe d'origine (public) changé.
        if (!via_ap(r)) return send_result(r, false, "le premier code se choisit depuis le point d'acces Trotalink");
        if (net_ap_default())
            return send_json(r, "{\"ok\":false,\"apdef\":1,\"msg\":\"changez d'abord le mot de passe d'origine du point d'acces\"}");
    }
    form_get(body, "nonce", nonce, sizeof nonce);
    form_get(body, "hn", hn, sizeof hn);
    form_get(body, "enc", enc, sizeof enc);
    form_get(body, "mac", mac, sizeof mac);
    form_get(body, "name", name, sizeof name);
    char dev[AUTH_DEV_HEX + 1];
    const char *err = auth_set_code(nonce, hn, enc, mac, name, dev);
    return err ? send_result(r, false, err) : send_dev(r, dev);
}

// Appareils autorisés (Réglages → Code d'accès) : liste et oubli d'un appareil (perdu, prêté…).
static esp_err_t h_devices(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    char me[AUTH_DEV_HEX + 2];
    hdr(r, "X-Dev", me, sizeof me);
    auth_devices_json(s_u.scan, sizeof s_u.scan, me);
    return send_json(r, s_u.scan);
}

static esp_err_t h_forget(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    char body[64], id[24] = "";
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    form_get(body, "id", id, sizeof id);
    bool ok = auth_forget(id);
    return send_result(r, ok, ok ? "appareil oublie : il devra ressaisir le code" : "appareil inconnu");
}

static esp_err_t h_wifi(httpd_req_t *r)
{
    if (!guard(r, G_NEED_CODE)) return ESP_OK;
    char body[400], ssid[40] = "", pass[72] = "";
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    form_get(body, "ssid", ssid, sizeof ssid);
    if (!secret_field(body, "pass", pass, sizeof pass)) return send_result(r, false, "requete invalide");
    const char *err = net_set_home(ssid, pass);
    return send_result(r, !err, err ? err : (ssid[0] ? "connexion en cours" : "Wi-Fi maison oublie"));
}

// Sans code : depuis le point d'accès seulement (comme G_AUTH) ; c'est la première étape
// obligatoire, avant le code, tant que le mot de passe est celui d'origine.
static esp_err_t h_appass(httpd_req_t *r)
{
    if (!guard(r, G_APPASS)) return ESP_OK;
    char body[300], pass[72] = "";
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    if (!secret_field(body, "pass", pass, sizeof pass)) return send_result(r, false, "requete invalide");
    const char *err = net_set_ap_pass(pass);
    return send_result(r, !err, err ? err : "mot de passe du point d'acces change");
}

// ---------- sauvegarde et restauration de la configuration ----------
// La page assemble le fichier (réglages de l'état, parcours de GET /api/course, secrets d'ici) et le
// chiffre avec une phrase de passe ; le relais ne voit jamais la phrase de passe. Les secrets
// (Wi-Fi, point d'accès, code montre, sel et clé H du code d'accès) voyagent chiffrés par la clé
// de l'appareil : la sauvegarde exige donc un code d'accès (G_NEED_CODE).
static esp_err_t h_backup(httpd_req_t *r)
{
    if (!guard(r, G_NEED_CODE)) return ESP_OK;
    char ssid[40], pass[72], ap[72], wc[40], salt[33], hash[65], ssj[80];
    char e_wp[2 * 72], e_ap[2 * 72], e_wc[2 * 40], e_s[2 * 33], e_h[2 * 65];
    net_home(ssid, sizeof ssid, pass, sizeof pass);
    net_ap_pass(ap, sizeof ap);
    watchauth_code(wc, sizeof wc);
    if (!auth_export(salt, hash)) return send_result(r, false, "pas de code d'acces");
    if (!auth_req_encrypt("wpass", pass, e_wp, sizeof e_wp) || !auth_req_encrypt("appass", ap, e_ap, sizeof e_ap) ||
        !auth_req_encrypt("wcode", wc, e_wc, sizeof e_wc) || !auth_req_encrypt("asalt", salt, e_s, sizeof e_s) ||
        !auth_req_encrypt("ahash", hash, e_h, sizeof e_h))
        return send_result(r, false, "chiffrement impossible");
    json_str(ssj, sizeof ssj, ssid);
    snprintf(s_u.text, sizeof s_u.text,
             "{\"ok\":true,\"c\":\"%s\",\"ssid\":\"%s\",\"x_wpass\":\"%s\",\"x_appass\":\"%s\",\"x_wcode\":\"%s\","
             "\"x_asalt\":\"%s\",\"x_ahash\":\"%s\"}",
             auth_req_ctr(), ssj, e_wp, e_ap, e_wc, e_s, e_h);
    memset(pass, 0, sizeof pass);
    memset(ap, 0, sizeof ap);
    memset(hash, 0, sizeof hash);
    app_event("Configuration sauvegardee (fichier chiffre par la page)");
    return send_json(r, s_u.text);
}

// Restauration. Boîtier au mot de passe d'origine du point d'accès (remis à zéro) : 1re étape, seul
// le mot de passe du point d'accès est remis (réponse again=1) ; la page refait la restauration une
// fois l'appareil reconnecté. Ensuite : réglages (carte principale), code montre, code d'accès, Wi-Fi
// maison. Le Wi-Fi et le point d'accès changent après la réponse (sinon elle serait perdue).
static esp_err_t h_restore(httpd_req_t *r)
{
    if (!guard(r, G_RESTORE)) return ESP_OK;
    char *body = s_u.text;
    if (read_body(r, body, 2048) < 0) return send_result(r, false, "requete invalide");
    char ap[72] = "", ssid[40] = "", wp[72] = "", wc[40] = "", salt[40] = "", hash[72] = "";
    bool has_ap = secret_field(body, "appass", ap, sizeof ap) && ap[0];
    if (net_ap_default()) {
        if (!has_ap) return send_result(r, false, "la sauvegarde ne contient pas de mot de passe du point d'acces");
        const char *err = net_set_ap_pass(ap);
        memset(ap, 0, sizeof ap);
        if (err) return send_result(r, false, err);
        return send_json(r, "{\"ok\":true,\"again\":1,\"msg\":\"mot de passe du point d'acces restaure : "
                            "reconnectez-vous a Trotalink avec ce mot de passe, puis relancez la restauration\"}");
    }
    // Réglages : transmis tels quels à la carte principale (mêmes champs que /api/settings).
    static const char *const keys[] = {"limit", "open", "hrmin", "hrmax", "wstart", "learn"};
    char set[160] = "", v[16];
    size_t k = 0;
    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++)
        if (form_get(body, keys[i], v, sizeof v) && v[0])
            k += (size_t)snprintf(set + k, sizeof set - k, "%s%s=%s", k ? "&" : "", keys[i], v);
    char res[200], msg[320] = "configuration restauree";
    bool eset = k && (!mainlink_call("/api/settings", set, res, sizeof res, 3000) || !strstr(res, "\"ok\":true"));
    if (eset)
        snprintf(msg, sizeof msg, "restauree, sauf les reglages de vitesse (carte principale)");
    // Tous les champs secrets sont lus AVANT de remettre le code d'accès : sans code, ils arrivent en
    // clair, et secret_field ne les accepte plus en clair dès qu'un code existe.
    char e[2];
    bool has_wc = (form_get(body, "x_wcode", e, sizeof e) || form_get(body, "wcode", e, sizeof e)) &&
                  secret_field(body, "wcode", wc, sizeof wc);
    bool wifi = form_get(body, "ssid", ssid, sizeof ssid) && ssid[0] && secret_field(body, "wpass", wp, sizeof wp);
    bool has_auth = secret_field(body, "asalt", salt, sizeof salt) && secret_field(body, "ahash", hash, sizeof hash) &&
                    salt[0] && hash[0];
    const char *ewc = has_wc ? watchauth_set_code(wc) : NULL;
    bool relogin = has_auth && auth_restore(salt, hash);
    memset(hash, 0, sizeof hash);
    char cur[72];
    net_ap_pass(cur, sizeof cur);
    bool newap = has_ap && strcmp(ap, cur) != 0;
    memset(cur, 0, sizeof cur);
    // Ce qui ne peut pas être remis est dit dans la réponse (le Wi-Fi change après, il serait trop tard).
    const char *eap = newap ? net_check_ap_pass(ap) : NULL, *ewf = wifi ? net_check_home(ssid, wp) : NULL;
    if (eap) newap = false;
    if (ewf) wifi = false;
    size_t ml = strlen(msg);
    if (ewc || eap || ewf || (has_auth && !relogin))
        snprintf(msg + ml, sizeof msg - ml, " ; PAS restaure :%s%s%s%s", ewc ? " code montre" : "",
                 eap ? " mot de passe du point d'acces" : "", ewf ? " Wi-Fi maison" : "",
                 has_auth && !relogin ? " code d'acces" : "");
    app_event("Configuration restauree depuis une sauvegarde");
    char out[440];
    snprintf(out, sizeof out, "{\"ok\":true,\"relogin\":%d,\"part\":%d,\"msg\":\"%s%s\"}", relogin,
             eset || ewc || eap || ewf || (has_auth && !relogin), msg,
             wifi || newap ? " ; le Wi-Fi va se reconnecter" : "");
    send_json(r, out);
    vTaskDelay(pdMS_TO_TICKS(500));   // laisser partir la réponse avant de changer le Wi-Fi
    if (newap) net_set_ap_pass(ap);
    if (wifi) net_set_home(ssid, wp);
    memset(ap, 0, sizeof ap);
    memset(wp, 0, sizeof wp);
    return ESP_OK;
}

// Remise à zéro complète des deux cartes (avant de donner, vendre ou jeter un boîtier) : la carte
// principale d'abord (elle refuse si la bande tourne), puis le relais. Corps : confirm=EFFACER.
static esp_err_t h_factory(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    char body[64], c[16] = "";
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    form_get(body, "confirm", c, sizeof c);
    if (strcmp(c, "EFFACER")) return send_result(r, false, "confirmation manquante");
    if (bundle_busy()) return send_result(r, false, "mise a jour en cours");
    char res[200];
    if (!mainlink_call("/api/factory", "", res, sizeof res, 3000))
        return send_result(r, false, "carte principale injoignable : rien n'a ete efface");
    if (!strstr(res, "\"ok\":true")) return send_json(r, res);
    const char *why = relay_factory_reset();
    if (why) return send_result(r, false, "carte principale remise a zero, relais refuse : mise a jour en cours");
    return send_result(r, true, "les deux cartes sont remises a zero et redemarrent");
}

static esp_err_t h_scan(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    net_scan_json(s_u.scan, sizeof s_u.scan);
    return send_json(r, s_u.scan);
}

static esp_err_t h_gh_check(httpd_req_t *r)
{
    if (!guard(r, G_POST)) return ESP_OK;
    ghu_request_check();
    return send_result(r, true, "verification lancee");
}

static esp_err_t h_gh_install(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    if (!set_update_peer(r, false)) return send_result(r, false, "requete invalide");
    const char *err = ghu_request_install();
    return send_result(r, !err, err ? err : "installation lancee : la carte redemarrera");
}

// Fichiers de l'application (écran d'accueil du téléphone).
extern const char manifest_start[] asm("_binary_manifest_webmanifest_start");
extern const char manifest_end[] asm("_binary_manifest_webmanifest_end");
extern const char icon192_start[] asm("_binary_icon_192_png_start");
extern const char icon192_end[] asm("_binary_icon_192_png_end");
extern const char svg_start[] asm("_binary_icon_svg_start");
extern const char svg_end[] asm("_binary_icon_svg_end");
extern const char svgm_start[] asm("_binary_icon_mask_svg_start");
extern const char svgm_end[] asm("_binary_icon_mask_svg_end");
extern const char apple_start[] asm("_binary_apple_touch_icon_png_start");
extern const char apple_end[] asm("_binary_apple_touch_icon_png_end");
extern const char tlauth_start[] asm("_binary_tlauth_js_start");
extern const char tlauth_end[] asm("_binary_tlauth_js_end");

static esp_err_t send_static(httpd_req_t *r, const char *type, const char *s, const char *e, bool txt)
{
    if (!guard(r, G_READ)) return ESP_OK;
    httpd_resp_set_type(r, type);
    httpd_resp_set_hdr(r, "Cache-Control", "max-age=86400");
    return httpd_resp_send(r, s, e - s - (txt ? 1 : 0));
}
static esp_err_t h_manifest(httpd_req_t *r)
{
    return send_static(r, "application/manifest+json", manifest_start, manifest_end, true);
}
static esp_err_t h_icon192(httpd_req_t *r) { return send_static(r, "image/png", icon192_start, icon192_end, false); }
static esp_err_t h_svg(httpd_req_t *r) { return send_static(r, "image/svg+xml", svg_start, svg_end, true); }
static esp_err_t h_svgm(httpd_req_t *r) { return send_static(r, "image/svg+xml", svgm_start, svgm_end, true); }
static esp_err_t h_apple(httpd_req_t *r) { return send_static(r, "image/png", apple_start, apple_end, false); }
static esp_err_t h_tlauth(httpd_req_t *r)
{
    return send_static(r, "text/javascript; charset=utf-8", tlauth_start, tlauth_end, true);
}

// Code montre (authentification du champ de données) : vide = supprimé.
static esp_err_t h_watchcode(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    char body[128], code[40] = "";
    if (read_body(r, body, sizeof body) < 0) return send_result(r, false, "requete invalide");
    if (!secret_field(body, "code", code, sizeof code)) return send_result(r, false, "requete invalide");
    const char *err = watchauth_set_code(code);
    return send_result(r, !err, err ? err : (code[0] ? "code montre enregistre" : "code montre supprime"));
}

// Redémarre le relais en mode « configuration Bluetooth » (app ESP BLE Provisioning).
static esp_err_t h_ble_setup(httpd_req_t *r)
{
    if (!guard(r, G_AUTH)) return ESP_OK;
    const char *why = bundle_busy() ? "refuse : mise a jour en cours" : provision_can_start();
    if (why) return send_result(r, false, why);
    send_result(r, true, "le relais redemarre en configuration Bluetooth pour 5 min");
    vTaskDelay(pdMS_TO_TICKS(500));
    provision_request();
    return ESP_OK;
}

void web_start(void)
{
    net_start();
    httpd_config_t c = HTTPD_DEFAULT_CONFIG();
    c.stack_size = 8192;
    c.max_uri_handlers = 44;   // 41 utilisés
    c.max_open_sockets = MAX_CLIENTS;   // RAM : téléphone + tablette suffisent (LWIP_MAX_SOCKETS = 10, DNS compris)
    c.lru_purge_enable = true;
    c.recv_wait_timeout = 5;   // une seule tâche : une connexion muette ne doit pas retarder un STOP
    // 4 connexions + 3 en attente : une demande en suspens chacune laisse encore un tampon Wi-Fi libre sur 8.
    c.backlog_conn = 3;
    httpd_handle_t s = NULL;
    ESP_ERROR_CHECK(httpd_start(&s, &c));
    s_srv = s;
    const httpd_uri_t uris[] = {
        {.uri = "/", .method = HTTP_GET, .handler = h_index},
        {.uri = "/api/state", .method = HTTP_GET, .handler = h_state},
        {.uri = "/api/hist", .method = HTTP_GET, .handler = h_hist},
        {.uri = "/api/log", .method = HTTP_GET, .handler = h_log},
        {.uri = "/api/journal", .method = HTTP_GET, .handler = h_journal},
        {.uri = "/api/stop", .method = HTTP_POST, .handler = h_stop},
        {.uri = "/api/session", .method = HTTP_POST, .handler = h_session},
        {.uri = "/api/resume", .method = HTTP_POST, .handler = h_resume},
        {.uri = "/api/follow", .method = HTTP_POST, .handler = h_follow},
        {.uri = "/api/settings", .method = HTTP_POST, .handler = h_settings},
        {.uri = "/api/ota", .method = HTTP_POST, .handler = h_ota},
        {.uri = "/api/challenge", .method = HTTP_GET, .handler = h_challenge},
        {.uri = "/api/login", .method = HTTP_POST, .handler = h_login},
        {.uri = "/api/code", .method = HTTP_POST, .handler = h_code},
        {.uri = "/api/wifi", .method = HTTP_POST, .handler = h_wifi},
        {.uri = "/api/appass", .method = HTTP_POST, .handler = h_appass},
        {.uri = "/api/factory", .method = HTTP_POST, .handler = h_factory},
        {.uri = "/api/wifi/scan", .method = HTTP_GET, .handler = h_scan},
        {.uri = "/api/devices", .method = HTTP_GET, .handler = h_devices},
        {.uri = "/api/devices/forget", .method = HTTP_POST, .handler = h_forget},
        {.uri = "/manifest.webmanifest", .method = HTTP_GET, .handler = h_manifest},
        {.uri = "/icon-192.png", .method = HTTP_GET, .handler = h_icon192},
        {.uri = "/tlauth.js", .method = HTTP_GET, .handler = h_tlauth},
        {.uri = "/icon.svg", .method = HTTP_GET, .handler = h_svg},
        {.uri = "/icon-mask.svg", .method = HTTP_GET, .handler = h_svgm},
        {.uri = "/apple-touch-icon.png", .method = HTTP_GET, .handler = h_apple},
        {.uri = "/apple-touch-icon-precomposed.png", .method = HTTP_GET, .handler = h_apple},
        {.uri = "/favicon.ico", .method = HTTP_GET, .handler = h_icon192},
        {.uri = "/api/gh/check", .method = HTTP_POST, .handler = h_gh_check},
        {.uri = "/api/gh/install", .method = HTTP_POST, .handler = h_gh_install},
        {.uri = "/api/ble_setup", .method = HTTP_POST, .handler = h_ble_setup},
        {.uri = "/api/watchcode", .method = HTTP_POST, .handler = h_watchcode},
        {.uri = "/api/course", .method = HTTP_GET, .handler = h_course_get},
        // Pas « /api/backup » : un filtre de sécurité (PC ou réseau) jette cette adresse sans réponse (vu le 2026-12-18).
        {.uri = "/api/config_export", .method = HTTP_GET, .handler = h_backup},
        {.uri = "/api/restore", .method = HTTP_POST, .handler = h_restore},
        {.uri = "/api/course", .method = HTTP_POST, .handler = h_course},
        {.uri = "/api/course_set", .method = HTTP_POST, .handler = h_course_set},
        {.uri = "/api/profiles", .method = HTTP_GET, .handler = h_profiles_get},
        {.uri = "/api/profile", .method = HTTP_POST, .handler = h_profile},
        {.uri = "/api/essai", .method = HTTP_GET, .handler = h_essai_get},
        {.uri = "/api/essai", .method = HTTP_POST, .handler = h_essai},
    };
    for (size_t i = 0; i < sizeof uris / sizeof uris[0]; i++) httpd_register_uri_handler(s, &uris[i]);
    httpd_register_err_handler(s, HTTPD_404_NOT_FOUND, on_404);
    captive_start();
}

