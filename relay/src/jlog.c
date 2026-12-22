// Journal des séances du relais : 128 Ko libres en fin de flash (après ota_1), hors table des partitions (une
// table changée ne s'installe pas par mise à jour). Voir components/journal.
#include "jlog.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include "app.h"
#include "bundle.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "esp_sntp.h"
#include "journal.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "uartlink.h"

static const char *TAG = "journal";

#define JLOG_ADDR 0x3E0000u
#define JLOG_SIZE 0x20000u            // 32 secteurs de 4 Ko
#define EPOCH_MIN 1735689600u         // 2025-01-01 : en dessous, l'heure du relais n'est pas réglée
#define CALM_MS 60000u                // pas de point depuis 1 min : bande arrêtée

static const esp_partition_t *s_part;
static journal_t s_j;
static bool s_on;
static uint32_t s_last_point_ms;
static bool s_sta;
static uint32_t s_sta_ms;
static bool s_sntp_started;
static volatile bool s_sntp_synced;   // rappel de lwIP (autre tâche)
static bool s_sntp_ok;                // heure donnée par Internet : la page ne la change plus

// Mise à jour en cours : rien n'est écrit (un secteur neuf à effacer bloquerait la puce ~50 ms et ferait perdre une
// trame de l'image). Les lignes restent dans le journal en mémoire de la page.
static bool updating(void) { return bundle_busy() || uartlink_ota_sending() || uartlink_ota_receiving(); }

static bool p_read(void *c, uint32_t off, void *b, uint32_t n) { return esp_partition_read(s_part, off, b, n) == ESP_OK; }
static bool p_write(void *c, uint32_t off, const void *b, uint32_t n) { return esp_partition_write(s_part, off, b, n) == ESP_OK; }
static bool p_erase(void *c, uint32_t off) { return esp_partition_erase_range(s_part, off, JR_SECTOR) == ESP_OK; }

uint32_t jlog_epoch(void)
{
    time_t t = time(NULL);
    return t >= (time_t)EPOCH_MIN ? (uint32_t)t : 0;
}

void jlog_start(void)
{
    // La zone ne doit chevaucher aucune partition (table des partitions changée un jour) : sinon, pas de journal.
    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL);
    for (; it; it = esp_partition_next(it)) {
        const esp_partition_t *p = esp_partition_get(it);
        if (p->address < JLOG_ADDR + JLOG_SIZE && p->address + p->size > JLOG_ADDR) {
            ESP_LOGW(TAG, "zone occupee par la partition %s : pas de journal", p->label);
            esp_partition_iterator_release(it);
            return;
        }
    }
    esp_err_t e = esp_partition_register_external(NULL, JLOG_ADDR, JLOG_SIZE, "journal", ESP_PARTITION_TYPE_DATA,
                                                  (esp_partition_subtype_t)0x99, &s_part);
    if (e != ESP_OK) {
        ESP_LOGW(TAG, "zone du journal indisponible (%s)", esp_err_to_name(e));
        return;
    }
    jr_flash_t f = {p_read, p_write, p_erase, NULL};
    // Le journal n'est relu que si la NVS dit qu'il appartient à ce boîtier (« jlog »/« clean », écrit après un
    // effacement complet). Marque absente (remise à zéro : NVS effacée, même coupée en route ; 1er démarrage) ou
    // illisible : tout est effacé d'abord, et si ça échoue le journal reste fermé.
    nvs_handle_t h;
    uint8_t clean = 0;
    if (nvs_open("jlog", NVS_READONLY, &h) == ESP_OK) {
        if (nvs_get_u8(h, "clean", &clean) != ESP_OK) clean = 0;
        nvs_close(h);
    }
    app_lock();
    s_on = jr_open(&s_j, &f, JLOG_SIZE / JR_SECTOR, clean == 1);
    app_unlock();
    if (clean != 1) {
        bool marked = false;
        if (s_on && nvs_open("jlog", NVS_READWRITE, &h) == ESP_OK) {
            marked = nvs_set_u8(h, "clean", 1) == ESP_OK && nvs_commit(h) == ESP_OK;
            nvs_close(h);
        }
        // Marque non écrite : journal vide, utilisable ; il sera simplement effacé de nouveau au prochain démarrage.
        if (!s_on) {
            ESP_LOGE(TAG, "journal ancien pas efface : ferme");
            // Événements de 87 caractères au plus (journal de la page) : commande complète sur sa propre ligne.
            app_event("Journal d'avant la remise a zero PAS efface : effacez-le par USB");
            app_event("Relais : esptool erase-region 0x3E0000 0x20000");
        } else if (!marked) {
            ESP_LOGW(TAG, "journal efface, marque non ecrite");
        }
    }
    app_lock();
    if (s_on) {
        char t[64];
        snprintf(t, sizeof t, "demarrage du relais %s", esp_app_get_description()->version);
        jr_segment(&s_j, app_now_ms(), 0, 0, t, true);
    }
    app_unlock();
    ESP_LOGI(TAG, "journal : %lu octets occupes sur %u", (unsigned long)jr_used(&s_j), (unsigned)JLOG_SIZE);
}

void jlog_event(const char *text)
{
    if (!s_on || updating()) return;
    app_lock();
    if (s_on) jr_event(&s_j, app_now_ms(), text);   // revu sous verrou : remise à zéro pendant l'attente
    app_unlock();
}

void jlog_point(uint16_t belt_cs, uint16_t cmd_cs, uint8_t hr)
{
    if (!s_on || updating()) return;
    app_lock();
    s_last_point_ms = app_now_ms();
    if (s_on) jr_point(&s_j, s_last_point_ms, belt_cs, cmd_cs, hr);
    app_unlock();
}

void jlog_run_start(void)
{
    if (!s_on || updating()) return;
    app_lock();
    if (s_on) jr_segment(&s_j, app_now_ms(), jlog_epoch(), app_now_ms() / 1000, "course", false);
    app_unlock();
}

bool jlog_erase(void)
{
    if (!s_part) return true;   // pas de zone du journal
    app_lock();
    // Plus aucune écriture jusqu'au redémarrage (vu sous verrou par les appels qui attendaient) : rien d'avant la
    // remise à zéro ne revient après l'effacement.
    s_on = false;
    bool ok = jr_erase_all(&s_j);
    app_unlock();
    if (!ok) ESP_LOGE(TAG, "journal : un secteur n'a pu etre ni efface ni mis a zero");
    return ok;
}

// Remise à zéro (jr_factory) : marque retirée d'abord, puis journal, puis toute la NVS.
static bool r_unmark(void *c)
{
    nvs_handle_t h;
    esp_err_t e = nvs_open("jlog", NVS_READWRITE, &h);
    if (e == ESP_ERR_NVS_NOT_FOUND) return true;   // jamais marqué
    if (e != ESP_OK) return false;
    e = nvs_erase_key(h, "clean");
    bool ok = (e == ESP_OK || e == ESP_ERR_NVS_NOT_FOUND) && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}
static bool r_journal(void *c) { return jlog_erase(); }
static bool r_settings(void *c) { return nvs_flash_erase() == ESP_OK; }

jr_reset_t jlog_factory_reset(void)
{
    jr_reset_ops_t ops = {r_unmark, r_journal, r_settings, NULL};
    return jr_factory(&ops);
}

static void set_time(uint32_t epoch)
{
    struct timeval tv = {.tv_sec = (time_t)epoch, .tv_usec = 0};
    settimeofday(&tv, NULL);
}

static bool s_time_pending;   // repère d'heure à écrire après une mise à jour

static void note_time(void)
{
    if (!s_on) return;
    if (updating()) {   // l'heure du relais est réglée ; le repère attend la fin de la mise à jour (jlog_tick)
        s_time_pending = true;
        return;
    }
    s_time_pending = false;
    app_lock();
    if (s_on) jr_time(&s_j, app_now_ms(), jlog_epoch());
    app_unlock();
}

void jlog_page_time(uint32_t epoch)
{
    if (s_sntp_ok || epoch < EPOCH_MIN) return;
    uint32_t now = jlog_epoch();
    if (now && (now > epoch ? now - epoch : epoch - now) <= 30) return;   // déjà à l'heure
    set_time(epoch);
    note_time();
    if (!now) app_event("Heure donnee par la page");
}

static void sntp_cb(struct timeval *tv) { s_sntp_synced = true; }

void jlog_sta_up(bool up)
{
    s_sta = up;
    s_sta_ms = app_now_ms();
}

void jlog_tick(void)
{
    uint32_t now = app_now_ms();
    bool calm = now - s_last_point_ms > CALM_MS && !updating();
    // Effacement du secteur suivant à l'avance (la puce est bloquée ~50 ms) : bande arrêtée seulement.
    if (s_on && calm) {
        app_lock();
        if (s_on) jr_prepare(&s_j);
        app_unlock();
    }
    // Heure par Internet : un seul petit paquet (UDP), une fois le Wi-Fi maison stable et la bande arrêtée ; puis
    // une fois par jour.
    if (s_sta && !s_sntp_started && calm && now - s_sta_ms > 60000) {
        s_sntp_started = true;
        esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
        esp_sntp_setservername(0, "pool.ntp.org");
        sntp_set_time_sync_notification_cb(sntp_cb);
        sntp_set_sync_interval(24u * 3600u * 1000u);
        esp_sntp_init();
    }
    if (s_time_pending && !updating()) note_time();   // mise à jour finie (ou abandonnée) : repère d'heure en retard
    if (s_sntp_synced && !updating()) {   // repère écrit après la mise à jour
        s_sntp_synced = false;
        bool first = !s_sntp_ok;
        s_sntp_ok = true;
        note_time();
        if (first) app_event("Heure donnee par Internet");
    }
}

// ---------- pages ----------
// Une seule tâche web : tampons hors de sa pile, partagés par les deux pages.

typedef struct {
    httpd_req_t *r;
    char b[640];
    size_t n;
    bool err;
    // liste
    bool have;
    uint32_t seg, t0, t1, epoch0, pts, evts;
    bool partial;
    bool first_out;
    // séances choisies
    uint32_t ids[16];
    int nids;
} out_t;

static void flush(out_t *o)
{
    if (o->n && !o->err && httpd_resp_send_chunk(o->r, o->b, (ssize_t)o->n) != ESP_OK) o->err = true;
    o->n = 0;
}

static void emit(out_t *o, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
static void emit(out_t *o, const char *fmt, ...)
{
    char l[JR_TEXT_MAX + 80];
    va_list ap;
    va_start(ap, fmt);
    int k = vsnprintf(l, sizeof l, fmt, ap);
    va_end(ap);
    if (k < 0) return;
    if ((size_t)k >= sizeof l) k = sizeof l - 1;
    if (o->n + (size_t)k > sizeof o->b) flush(o);
    memcpy(o->b + o->n, l, (size_t)k);
    o->n += (size_t)k;
}

static void end_seg(out_t *o)
{
    if (!o->have) return;
    emit(o, "%s[%lu,%lu,%lu,%lu,%lu,%lu,%d]", o->first_out ? "" : ",", (unsigned long)o->seg, (unsigned long)o->t0,
         (unsigned long)o->t1, (unsigned long)o->epoch0, (unsigned long)o->pts, (unsigned long)o->evts, o->partial);
    o->first_out = false;
    o->have = false;
}

static bool list_cb(const jr_rec_t *r, void *ctx)
{
    out_t *o = ctx;
    if (!o->have || r->seg != o->seg) {
        end_seg(o);
        o->have = true;
        o->seg = r->seg;
        o->t0 = r->t;
        o->partial = r->type != JR_SEG;
        o->epoch0 = 0;
        o->pts = o->evts = 0;
    }
    o->t1 = r->t;
    if (r->type == JR_PT) o->pts++;
    if (r->type == JR_EVT) o->evts++;
    if ((r->type == JR_SEG || r->type == JR_TIME) && r->epoch >= EPOCH_MIN && !o->epoch0) o->epoch0 = r->epoch - r->t / 10;
    return !o->err;
}

// Copie du journal (sous verrou) : la lecture se fait ensuite sans bloquer le relais ; ce qui s'écrit entre-temps
// n'est pas lu, un secteur effacé pendant la lecture arrête seulement sa lecture.
static bool snapshot(journal_t *j)
{
    app_lock();
    *j = s_j;
    app_unlock();
    return s_on;
}

static out_t o;
static journal_t j;

esp_err_t jlog_send_list(httpd_req_t *r)
{
    memset(&o, 0, sizeof o);
    o.r = r;
    o.first_out = true;
    bool on = snapshot(&j);
    httpd_resp_set_type(r, "application/json");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    emit(&o, "{\"on\":%d,\"size\":%u,\"used\":%lu,\"now\":%lu,\"segs\":[", on, (unsigned)JLOG_SIZE,
         (unsigned long)(on ? jr_used(&j) : 0), (unsigned long)jlog_epoch());
    if (on) jr_iter(&j, list_cb, &o);
    end_seg(&o);
    emit(&o, "]}");
    flush(&o);
    if (o.err) return ESP_FAIL;
    return httpd_resp_send_chunk(r, NULL, 0);
}

static bool seg_cb(const jr_rec_t *r, void *ctx)
{
    out_t *o = ctx;
    bool want = false;
    for (int i = 0; i < o->nids && !want; i++) want = o->ids[i] == r->seg;
    if (!want) return !o->err;
    char t[JR_TEXT_MAX + 1];
    snprintf(t, sizeof t, "%s", r->text);
    for (char *c = t; *c; c++)
        if (*c == '\n' || *c == '\r') *c = ' ';
    switch (r->type) {
    case JR_SEG:
        emit(o, "S %lu %lu %lu %lu %s\n", (unsigned long)r->seg, (unsigned long)r->t, (unsigned long)r->epoch,
             (unsigned long)r->uptime_s, t);
        break;
    case JR_EVT: emit(o, "E %lu %lu %s\n", (unsigned long)r->seg, (unsigned long)r->t, t); break;
    case JR_PT:
        emit(o, "P %lu %lu %u %u %u\n", (unsigned long)r->seg, (unsigned long)r->t, r->belt, r->cmd, r->hr);
        break;
    case JR_TIME: emit(o, "T %lu %lu %lu\n", (unsigned long)r->seg, (unsigned long)r->t, (unsigned long)r->epoch); break;
    default: break;
    }
    return !o->err;
}

esp_err_t jlog_send_segments(httpd_req_t *r, const char *ids)
{
    memset(&o, 0, sizeof o);
    o.r = r;
    for (const char *p = ids; *p;) {
        char *e;
        unsigned long v = strtoul(p, &e, 10);
        if (e == p) break;
        if (o.nids == 16) {   // la page découpe par 16 : plus, ce serait un rapport incomplet sans le dire
            httpd_resp_set_status(r, "400 Bad Request");
            return httpd_resp_sendstr(r, "16 seances au plus par demande");
        }
        o.ids[o.nids++] = (uint32_t)v;
        p = *e == ',' ? e + 1 : e;
    }
    bool on = snapshot(&j);
    httpd_resp_set_type(r, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    emit(&o, "# trotalink-journal/1 relais %s\n", esp_app_get_description()->version);
    if (on && o.nids) jr_iter(&j, seg_cb, &o);
    flush(&o);
    if (o.err) return ESP_FAIL;
    return httpd_resp_send_chunk(r, NULL, 0);
}
