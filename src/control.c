#include "control.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "ble.h"
#include "remote.h"
#include "driver/gpio.h"
#include "esp_random.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "uartlink.h"

static const char *TAG = "ctrl";

#define TICK_MS 100
#define BOOT_GPIO 9

app_t g_app;
static SemaphoreHandle_t s_lock;

// Actions à exécuter hors verrou par la tâche de contrôle.
static struct {
    bool stop, pause, start, speed;
    uint16_t speed_cs;
} s_pending;

// Commande manuelle (console série) : le départ et toute hausse de 0,5 km/h ou plus attendent l'alerte de 5 s,
// comme partout ailleurs. Sous verrou.
static struct {
    bool on, start;
    uint16_t cs;
    uint32_t t0;
} s_man;

#define LOG_N 40
static struct {
    uint32_t t_ms;
    char text[88];
} s_log[LOG_N];

// Début et fin d'une mise à jour : l'état (g_app.upd) et la coupure du Bluetooth changent ensemble.
// Toujours pris avant app_lock, jamais l'inverse.
static SemaphoreHandle_t s_upd_lock;
static bool s_upd_lost;   // fin déclarée faute de nouvelles du relais : à reprendre s'il annonce que ça continue

void app_lock(void) { xSemaphoreTakeRecursive(s_lock, portMAX_DELAY); }
void app_unlock(void) { xSemaphoreGiveRecursive(s_lock); }
uint32_t app_now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

void app_event(const char *fmt, ...)
{
    char b[96];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    ESP_LOGI("evt", "%s", b);
    app_lock();
    strncpy(g_app.last_event, b, sizeof g_app.last_event - 1);
    s_log[g_app.event_seq % LOG_N].t_ms = app_now_ms();
    strncpy(s_log[g_app.event_seq % LOG_N].text, b, sizeof s_log[0].text - 1);
    s_log[g_app.event_seq % LOG_N].text[sizeof s_log[0].text - 1] = 0;
    g_app.event_seq++;
    app_unlock();
    remote_event(b);   // journal de la page (servie par le relais)
}

// Texte qui peut dépasser une ligne du journal (87 caractères) : motif complet, sur plusieurs lignes.
void app_event_long(const char *title, const char *text)
{
    size_t n = strlen(text);
    if (strlen(title) + 1 + n <= 87) {
        app_event("%s %s", title, text);
        return;
    }
    app_event("%s", title);
    while (n) {
        size_t k = n;
        if (k > 87) {
            for (k = 87; k > 40 && text[k] != ' '; k--) {}
            if (text[k] != ' ') k = 87;
        }
        app_event("%.*s", (int)k, text);
        text += k;
        n -= k;
        while (n && *text == ' ') text++, n--;
    }
}

// Journal en JSON, du plus ancien au plus récent : [[t_ms,"texte"],...]
size_t app_log_json(char *out, size_t n)
{
    size_t k = 0;
    app_lock();
    uint32_t end = g_app.event_seq;
    uint32_t start = end > LOG_N ? end - LOG_N : 0;
    k += (size_t)snprintf(out + k, n - k, "[");
    for (uint32_t i = start; i < end && k < n - 120; i++) {
        const char *s = s_log[i % LOG_N].text;
        k += (size_t)snprintf(out + k, n - k, "%s[%lu,\"", i > start ? "," : "", (unsigned long)s_log[i % LOG_N].t_ms);
        for (; *s && k < n - 8; s++) {
            if (*s == '"' || *s == '\\') out[k++] = '\\';
            out[k++] = (*s >= 0x20 && *s < 0x7f) ? *s : ' ';
        }
        k += (size_t)snprintf(out + k, n - k, "\"]");
    }
    k += (size_t)snprintf(out + k, n - k, "]");
    app_unlock();
    return k;
}

// ---------- profils par montre ----------
// Le profil de la montre identifiée par son champ remplace les réglages du suivi du boîtier
// (étape ouverte, bornes FC, vitesses apprises) et peut abaisser la limite (jamais la relever).
// Le démarrage par la montre reste un réglage du boîtier (armement avant toute identification).

static const profile_t *active_prof(void)
{
    int i = g_app.prof_active;
    return i >= 0 && i < g_app.profiles.n ? &g_app.profiles.p[i] : NULL;
}

static wf_settings_t wf_cfg(void)
{
    const profile_t *p = active_prof();
    wf_settings_t c = {p ? p->open_cs : g_app.settings.open_cs, p ? p->hr_min_cs : g_app.settings.hr_min_cs,
                       p ? p->hr_max_cs : g_app.settings.hr_max_cs, g_app.settings.watch_start,
                       !g_app.settings.learn || !p};   // sans profil actif : rien d'appris, rien d'utilisé
    return c;
}

// Sous verrou : limite effective, réglages du suivi et vitesses apprises du profil actif.
static void apply_profile(void)
{
    const profile_t *p = active_prof();
    safety_set_user_limit(&g_app.safety, prof_limit(g_app.settings.user_limit_cs, p));
    wf_settings_t c = wf_cfg();
    wf_set_settings(&g_app.wf, &c);
    wf_set_learn(&g_app.wf, p ? &p->learn : NULL);
    g_app.prof_rev++;
}

// Hors verrou : copie de la table puis écriture en flash (une à la fois : UART et tâche de commande).
// Échec : la table reste en mémoire, nouvel essai toutes les minutes.
static SemaphoreHandle_t s_save_lock;
static volatile bool s_prof_unsaved;

static bool save_profiles(void)
{
    static profiles_t t;
    char lock[PROF_ID_LEN];
    xSemaphoreTake(s_save_lock, portMAX_DELAY);
    app_lock();
    t = g_app.profiles;
    memcpy(lock, g_app.prof_lock, sizeof lock);
    app_unlock();
    bool ok = profiles_save(&t, lock), was = s_prof_unsaved;
    s_prof_unsaved = !ok;
    xSemaphoreGive(s_save_lock);
    if (!ok && !was) app_event("Profils non enregistres (memoire flash) : perdus si la carte redemarre");
    return ok;
}

// Action de la page : la réponse ne dit « fait » que si la flash a suivi.
static bool save_profiles_msg(char *msg, int n)
{
    if (save_profiles()) return true;
    snprintf(msg, n, "applique, mais pas enregistre (memoire flash) : perdu si la carte redemarre");
    return false;
}

// Mesure FC / vitesse retenue (étape FC tenue, allure stable) : sous verrou, gardée dans le profil actif.
typedef struct {
    bool ok;
    uint8_t bpm;
    uint16_t cs;
    char name[PROF_NAME_MAX + 1];
} learned_t;

static learned_t take_learned(void)
{
    learned_t l = {0};
    if (!g_app.wf.learn_dirty) return l;
    g_app.wf.learn_dirty = false;
    int i = g_app.prof_active;
    if (i < 0 || i >= g_app.profiles.n) return l;
    g_app.profiles.p[i].learn = g_app.wf.learn;
    memcpy(l.name, g_app.profiles.p[i].name, sizeof l.name);
    l.bpm = g_app.wf.learned_bpm;
    l.cs = g_app.wf.learned_cs;
    l.ok = true;
    g_app.prof_rev++;
    return l;
}

static void keep_learned(const learned_t *l)   // hors verrou
{
    if (!l->ok) return;
    app_event("Mesure retenue : %u bpm a %u.%u km/h (profil '%s')", l->bpm, l->cs / 100, (l->cs % 100) / 10, l->name);
    save_profiles();
}

void control_init(void)
{
    s_lock = xSemaphoreCreateRecursiveMutex();
    s_save_lock = xSemaphoreCreateMutex();
    s_upd_lock = xSemaphoreCreateRecursiveMutex();
    memset(&g_app, 0, sizeof g_app);
    settings_load(&g_app.settings);
    profiles_load(&g_app.profiles, g_app.prof_lock);
    g_app.prof_active = -1;   // réglages du boîtier jusqu'à l'identification d'une montre
    g_app.prof_rev = (uint16_t)esp_random();   // au hasard : après un redémarrage, pas celle d'une copie ancienne du relais
    course_store_load(&g_app.course);
    safety_init(&g_app.safety, g_app.settings.user_limit_cs);
    fp_init(&g_app.fp);
    runner_init(&g_app.runner);
    wf_settings_t c = wf_cfg();
    wf_init(&g_app.wf, &c);
    wf_set_tm(&g_app.wf, false);
    es_init(&g_app.essai);
    if (g_app.settings.watch_start) {
        g_app.mode = MODE_WATCH;
        wf_arm(&g_app.wf, 0);
    }
    history_reset();
}

// Retour au mode normal après l'essai du matériel (sous verrou).
static void essai_leave(uint32_t now)
{
    if (g_app.mode != MODE_ESSAI) return;
    if (g_app.settings.watch_start) {
        g_app.mode = MODE_WATCH;
        wf_arm(&g_app.wf, now);
    } else {
        g_app.mode = MODE_IDLE;
    }
}

// Identifiant salé du tapis : adresse Bluetooth (+ numéro de série s'il est lu). Sous verrou.
static void tm_make_id(void)
{
    if (!g_app.tm_addr_known) return;
    uint8_t d[6 + sizeof g_app.dis[0]], salt[16];
    size_t n = 6, sl = strlen(g_app.dis[DIS_SERIAL]);
    memcpy(d, g_app.tm_addr, 6);
    memcpy(d + 6, g_app.dis[DIS_SERIAL], sl);
    n += sl;
    ident_salt(salt);
    es_machine_id(salt, d, n, 't', g_app.tm_id);
    memset(salt, 0, sizeof salt);
}

// Départ ou reprise refusé faute de tapis (watchfollow, no_tm).
/* 87 caracteres au plus : tableau text[88] du journal de la page (relay/src/applog.c). */
#define NO_TM_EVENT "Depart refuse : tapis non connecte (tapis pret : arreter puis relancer le chrono)"

// Départ par le chrono de la montre (armé → départ) : nouvelle séance du journal et de l'historique, distance du
// footpod à 0 et parcours recalé au « départ au km », comme une séance lancée par la page. Sous app_lock.
static void on_watch_start(void)
{
    history_reset();
    fp_reset_distance(&g_app.fp);
    g_app.wf.step_dist_start_m = 0;   // étape à la distance : comptée depuis la même origine (bande arrêtée avant)
    crs_on_distance_reset(&g_app.course);
}

// ---------- événements ----------

void control_on_tm_link(bool up)
{
    app_lock();
    uint32_t now = app_now_ms();   // sous verrou : jamais avant une heure déjà notée par une autre tâche
    bool was_up = g_app.tm_connected;
    g_app.tm_connected = up;
    g_app.tm_ready = false;
    wf_set_tm(&g_app.wf, false);
    if (!up && !was_up) {
        // Tentative de connexion échouée : rien n'était connecté, la raison reste la même.
        app_unlock();
        return;
    }
    if (g_app.mode == MODE_ESSAI) es_on_link(&g_app.essai, up, now);
    if (up) {
        g_app.tm_rssi = 0;
        g_app.tm_rssi_min = 0;
        g_app.dis_done = false;
        memset(g_app.dis, 0, sizeof g_app.dis);
    }
    if (!up) {
        // Aucune consigne ne sera renvoyée à la reconnexion : on repart suspendu.
        safety_suspend(&g_app.safety, SUSP_LINK_LOST);
        bs_clear(&g_app.beltstop);
        if (g_app.mode == MODE_WORKOUT) runner_suspend(&g_app.runner, now);
        if (g_app.mode == MODE_WATCH) wf_on_link_lost(&g_app.wf, now);
        fp_on_disconnect(&g_app.fp);
        crs_on_link_lost(&g_app.course);
        g_app.incline_ok = false;
        g_app.irange_known = false;
        g_app.tm_speed_cs = 0;
        g_app.warning = false;
    }
    app_unlock();
}

void control_on_tm_ready(void)
{
    app_lock();
    g_app.tm_ready = true;
    wf_set_tm(&g_app.wf, true);
    app_unlock();
}

void control_on_range(const ftms_speed_range_t *r)
{
    app_lock();
    g_app.range = *r;
    g_app.range_known = true;
    safety_set_range(&g_app.safety, r->min_cs, r->max_cs, r->step_cs);
    app_unlock();
}

void control_on_incline_range(const ftms_incline_range_t *r)
{
    app_lock();
    g_app.irange = *r;
    g_app.irange_known = true;
    g_app.incline_ok = true;
    crs_set_range(&g_app.course, r->min_dp, r->max_dp, r->step_dp);
    app_unlock();
}

// Identifiant salé de la montre (§ 5.1) : empreinte du champ de données, sinon adresse d'identité
// stable de la liaison footpod, sinon aucun. Sous verrou.
static void watch_make_id(void)
{
    uint8_t salt[16];
    ident_salt(salt);
    if (g_app.w_ident_ok && ws_ident_has_hash(&g_app.w_ident)) {
        es_machine_id(salt, g_app.w_ident.hash, WS_IDENT_HASH_LEN, 'm', g_app.w_id);
        g_app.w_id_src = 1;
    } else if (g_app.w_addr_ok) {
        es_machine_id(salt, g_app.w_addr, 6, 'm', g_app.w_id);
        g_app.w_id_src = 2;
    } else {
        g_app.w_id[0] = 0;
        g_app.w_id_src = 0;
    }
    memset(salt, 0, sizeof salt);
}

// Champ d'une autre montre que celle imposée par la page : le relais le déconnecte et le refuse 60 s
// (message sans attente de réponse : on est dans la tâche de réception de l'UART).
static void hr_check_tick(uint32_t now);   // plus bas, avec les profils

static char s_followed[PROF_ID_LEN];   // dernière montre suivie (sous verrou)

static void refuse_field(void)
{
    // Avec le n° de la connexion refusée : si un autre champ a pris la place entre-temps, il n'est pas touché.
    char cmd[20];
    int k = snprintf(cmd, sizeof cmd, "champ_refuse %u", g_app.relay_conn_seq);
    uartlink_send_msg(MSG_CMD, 0, cmd, (size_t)k);
}

void control_on_watch_ident(const ws_ident_t *m)
{
    if (control_updating()) return;   // pas de profil créé ni changé ; renvoyé toutes les 10 s
    char part[13], fw[8];
    ws_ident_part(m, part);
    ws_ident_fw(m, fw);
    app_lock();
    bool same = g_app.w_ident_ok && !memcmp(&g_app.w_ident, m, sizeof *m);
    g_app.w_ident = *m;
    g_app.w_ident_ok = true;
    watch_make_id();
    // Profil de cette montre (identifiant du champ seulement : l'adresse Bluetooth ne suit pas le champ).
    bool foreign = false, created = false, activated = false;
    char name[PROF_NAME_MAX + 1] = "", evicted[PROF_NAME_MAX + 1] = "";
    if (g_app.w_id_src == 1) {
        foreign = g_app.prof_lock[0] && strcmp(g_app.w_id, g_app.prof_lock) != 0;
        g_app.w_foreign = foreign;
        if (!foreign) {
            char def[PROF_NAME_MAX + 1];
            snprintf(def, sizeof def, part[0] ? "Montre %s" : "Montre", part);
            prof_defaults_t d = {g_app.settings.open_cs, g_app.settings.hr_min_cs, g_app.settings.hr_max_cs};
            // Même identification renvoyée par le relais (toutes les 10 s) : un profil supprimé entre-temps
            // n'est recréé qu'à la prochaine connexion de la montre, comme la page l'annonce.
            int i = same && prof_find(&g_app.profiles, g_app.w_id) < 0
                        ? -1
                        : prof_use(&g_app.profiles, g_app.w_id, def, &d, &created, evicted);
            if (i >= 0 && (created || i != g_app.prof_active)) {
                g_app.prof_active = (int8_t)i;
                activated = true;
                apply_profile();
                if (s_followed[0] && strcmp(s_followed, g_app.w_id)) {
                    wf_change_watch(&g_app.wf);
                    g_app.watch_switched = true;   // une hausse de la précédente pas encore partie ne partira pas
                } else wf_forget_measures(&g_app.wf, app_now_ms());
                snprintf(s_followed, sizeof s_followed, "%s", g_app.w_id);
            }
            if (i >= 0) memcpy(name, g_app.profiles.p[i].name, sizeof name);
        }
    }
    uint16_t lim = safety_effective_max(&g_app.safety);
    app_unlock();
    if (!same)
        app_event("Montre identifiee par le champ : %s, firmware %s", part[0] ? part : "piece inconnue", fw[0] ? fw : "inconnu");
    if (foreign) {
        if (!same) app_event("Montre non suivie (une autre est choisie dans la page) : champ deconnecte");
        refuse_field();
    }
    if (evicted[0]) app_event("Profil '%s' oublie (%d profils au plus)", evicted, PROF_MAX);
    if (created) app_event("Nouveau profil '%s' (reglages du boitier, a ajuster dans la page)", name);
    if (activated) app_event("Profil '%s' actif (limite %u.%02u km/h)", name, lim / 100, lim % 100);
    if (created || activated) save_profiles();
}

void control_on_relay_field(bool connected, uint8_t seq)
{
    app_lock();
    // Nouvelle connexion du champ (ou champ parti) : l'identification d'avant ne vaut plus, jusqu'au
    // prochain message 'I' (le champ l'envoie juste après l'authentification).
    bool reset = (seq && g_app.relay_conn_seq && seq != g_app.relay_conn_seq) || !connected;
    if (seq) g_app.relay_conn_seq = seq;
    if (reset && g_app.w_ident_ok) {
        g_app.w_ident_ok = false;
        g_app.w_foreign = false;
        watch_make_id();
    }
    app_unlock();
}

void control_on_watch_addr(const uint8_t addr[6])
{
    app_lock();
    g_app.w_addr_ok = addr != NULL;
    if (addr) memcpy(g_app.w_addr, addr, 6);
    watch_make_id();
    app_unlock();
}

void control_on_tm_addr(const uint8_t addr[6])
{
    app_lock();
    memcpy(g_app.tm_addr, addr, 6);
    g_app.tm_addr_known = true;
    tm_make_id();
    app_unlock();
}

void control_on_dis(int idx, const char *s)
{
    app_lock();
    if (idx >= 0 && idx < DIS_N && s) {
        // Texte imprimable seulement (il peut partir dans un rapport public). Un saut de ligne devient
        // « / » : le T900D envoie « Console: 1.8.0\r\nBluetooth: V2.7.x » en Firmware Revision.
        size_t k = 0, cap = sizeof g_app.dis[0] - 1;
        bool sep = false;
        for (; *s && k < cap; s++) {
            if (*s == '\r' || *s == '\n' || *s == '\t') { sep = k > 0; continue; }
            if (*s < 0x20 || *s >= 0x7f || *s == '"' || *s == '\\') continue;
            if (sep) {
                if (k + 3 >= cap) break;
                while (k && g_app.dis[idx][k - 1] == ' ') k--;
                memcpy(g_app.dis[idx] + k, " / ", 3);
                k += 3;
                sep = false;
            }
            g_app.dis[idx][k++] = *s;
        }
        while (k && g_app.dis[idx][k - 1] == ' ') k--;
        g_app.dis[idx][k] = 0;
    } else if (idx < 0) {
        g_app.dis_done = true;
        tm_make_id();   // avec le numéro de série s'il a été lu
    }
    app_unlock();
}

void control_on_cp_response(uint8_t op, uint8_t result)
{
    app_lock();
    uint32_t now = app_now_ms();   // sous verrou : jamais avant une heure déjà notée par une autre tâche
    if (g_app.mode == MODE_ESSAI) es_on_cp(&g_app.essai, op, result, now);
    app_unlock();
}

void control_on_features(const ftms_feature_t *f)
{
    app_lock();
    g_app.feat = *f;
    g_app.feat_known = true;
    if (f->target & FTMS_TARGET_INCLINE) g_app.incline_ok = true;   // plage peut-être absente : 0 % au plus bas
    app_unlock();
    if (!(f->target & FTMS_TARGET_INCLINE)) app_event("Tapis : consigne d'inclinaison non annoncee");
}

// Bande relancée à la console après un arrêt ou la clé remise (sous verrou) : action explicite, le suivi
// de la montre reprend. Le T900D peut revenir de lui-même à sa vitesse d'avant l'arrêt et l'annoncer en
// Status 0x05 : sans safety_note_restart, c'était pris pour un geste « + » et le suivi restait suspendu
// (vu le 2026-12-21).
static void console_restart(uint32_t now)
{
    bs_clear(&g_app.beltstop);
    if (g_app.mode != MODE_WATCH) return;
    wf_state_t before = g_app.wf.state;
    wf_on_console(&g_app.wf, SEV_CONSOLE_START, g_app.tm_speed_cs, now);
    if (before == WF_RUNNING || g_app.wf.state != WF_RUNNING) return;
    safety_resume(&g_app.safety);
    safety_note_restart(&g_app.safety, g_app.beltstop.stop_cs, now);
    app_event("Demarrage console : suivi de la montre repris");
}

void control_on_tm_data(const ftms_treadmill_data_t *d)
{
    app_lock();
    uint32_t now = app_now_ms();   // sous verrou : jamais avant une heure déjà notée par une autre tâche
    g_app.tm_last_data_ms = now;
    if (d->has_speed) {
        // Journal : une ligne quand la vitesse rapportée est restée stable 1 s (pas pendant une rampe).
        static uint16_t logged = 0xFFFF, cand = 0xFFFF;
        static uint32_t cand_since;
        if (d->speed_cs != cand) {
            cand = d->speed_cs;
            cand_since = now;
        } else if (cand != logged && now - cand_since >= 1000) {
            logged = cand;
            app_event("<- tapis rapporte %u.%02u km/h", cand / 100, cand % 100);
        }
        g_app.tm_speed_cs = d->speed_cs;
        if (bs_on_speed(&g_app.beltstop, d->speed_cs)) console_restart(now);   // Status 0x04 absent ou en retard
        fp_on_treadmill_speed(&g_app.fp, now, d->speed_cs);
    }
    if (d->has_distance) g_app.tm_distance_m = d->distance_m;
    if (d->has_incline) g_app.tm_incline_dp = d->incline_dp;
    if (d->has_hr && d->hr_bpm && g_app.mode == MODE_ESSAI) es_on_tm_hr(&g_app.essai, d->hr_bpm);
    app_unlock();
}

void control_on_tm_status(const ftms_status_t *s)
{
    app_lock();
    uint32_t now = app_now_ms();   // sous verrou : jamais avant une heure déjà notée par une autre tâche
    if (s->op == FTMS_ST_TARGET_INCLINE && s->has_value &&
        crs_on_status_incline(&g_app.course, (int16_t)s->value, now))
        app_event("Inclinaison changee a la console : parcours suspendu (Reprendre pour le relancer)");
    safety_event_t ev = safety_on_status(&g_app.safety, s->op, s->has_value, s->value, now);
    if (g_app.mode == MODE_ESSAI) {
        // Relevé brut pour le rapport et la mise au point (ex. clé retirée : 0x03, ou 0x02 sur le T900D ?).
        if (s->has_value) app_event("Essai : Status 0x%02x (%s), valeur %ld", s->op, ftms_status_name(s->op), (long)s->value);
        else app_event("Essai : Status 0x%02x (%s)", s->op, ftms_status_name(s->op));
        bool expected = es_on_status(&g_app.essai, ev, s->op, s->has_value, s->value, now);
        if (expected) ESP_LOGI(TAG, "STATUS %s attendu par l'essai", ftms_status_name(s->op));
    }
    if (ev == SEV_ECHO) {
        ESP_LOGI(TAG, "STATUS %s (echo de notre commande)", ftms_status_name(s->op));
        if (s->op == FTMS_ST_STOPPED_BY_USER) tm_stop_settled(false);
    } else if (ev != SEV_IGNORED) {
        // Arrêt, clé ou départ à la console : plus d'arrêt à renvoyer. Pas pour « + », « − » ou un contrôle perdu : la
        // bande tourne encore.
        if (ev != SEV_CONSOLE_SPEED && ev != SEV_CONTROL_LOST) tm_stop_settled(true);
        char val[16] = "";
        if (ev == SEV_CONSOLE_SPEED)
            snprintf(val, sizeof val, " %u.%02u", (unsigned)s->value / 100, (unsigned)s->value % 100);
        app_event("STATUS %s%s%s", ftms_status_name(s->op), val,
                  g_app.safety.suspended ? " : commande suspendue" : "");
        if (ev == SEV_CONSOLE_STOP || ev == SEV_CONSOLE_PAUSE || ev == SEV_SAFETY_KEY)
            bs_on_stop(&g_app.beltstop, g_app.tm_speed_cs);
        if (g_app.mode == MODE_WORKOUT && ev != SEV_CONSOLE_START) runner_suspend(&g_app.runner, now);
        if (ev == SEV_CONSOLE_START) console_restart(now);
        else if (g_app.mode == MODE_WATCH) wf_on_console(&g_app.wf, ev, g_app.tm_speed_cs, now);
    }
    app_unlock();
}

void control_on_hr(uint8_t bpm)
{
    app_lock();
    uint32_t now = app_now_ms();   // sous verrou : jamais avant une heure déjà notée par une autre tâche
    g_app.hr_bpm = bpm;
    if (hrreg_valid_bpm(bpm)) {
        g_app.hr_last_ms = now;
        runner_on_hr(&g_app.runner, bpm, now);
        wf_on_hr(&g_app.wf, bpm, now);
    }
    app_unlock();
}

// Montre suivie imposée : délai laissé au champ pour s'identifier (il essaie 5 fois, toutes les 5 s).
#define NOID_MS 40000
static uint8_t s_noid_seq;   // n° de connexion surveillée, 0 : aucune
static uint32_t s_noid_ms;

void control_on_step(const ws_msg_t *m)
{
    if (control_updating()) return;   // mise à jour : ni départ, ni suivi
    app_lock();
    uint32_t now = app_now_ms();   // sous verrou : jamais avant une heure déjà notée par une autre tâche
    g_app.step_msgs++;
    g_app.step_last_ms = now;
    // Montre suivie imposée : étapes d'une autre montre, ou d'un champ pas encore identifié, ignorées
    // (pour le suivi, ce sont des étapes perdues : vitesse gardée, reprise quand la bonne revient).
    if (g_app.prof_lock[0] && (g_app.w_id_src != 1 || strcmp(g_app.w_id, g_app.prof_lock) != 0)) {
        static uint32_t last_log;
        // Champ jamais identifié (message 'I' perdu, champ trop ancien) : il garderait la seule place.
        bool drop = false;
        if (g_app.w_id_src != 1 && g_app.relay_conn_seq) {
            if (s_noid_seq != g_app.relay_conn_seq) {
                s_noid_seq = g_app.relay_conn_seq;
                s_noid_ms = now;
            } else if (now - s_noid_ms > NOID_MS) {
                s_noid_ms = now;
                drop = true;
            }
        }
        bool log = now - last_log > 60000;
        if (log) last_log = now;
        app_unlock();
        if (log) app_event("Etapes ignorees : ce n'est pas la montre suivie (ou pas encore identifiee)");
        if (drop) {
            app_event("Champ non identifie depuis %d s : deconnecte", NOID_MS / 1000);
            refuse_field();
        }
        return;
    }
    s_noid_seq = 0;
    wf_out_t o;
    wf_state_t before = g_app.wf.state;
    bool no_tm = g_app.wf.no_tm;
    bool step_change = !g_app.wf.have_msg || g_app.wf.msg.index != m->index ||
                       g_app.wf.msg.workout_active != m->workout_active || g_app.wf.msg.timer != m->timer;
    wf_on_msg(&g_app.wf, m, (float)fp_distance_dm(&g_app.fp) / 10.0f, now, &o);
    if (step_change)
        ESP_LOGI(TAG, "montre : entr. %d, chrono %u, etape %u type %u %u-%u, duree %u/%u ; suiv. %d type %u",
                 m->workout_active, m->timer, m->index, m->cur.type, m->cur.lo, m->cur.hi, m->cur.dur_type,
                 m->cur.dur, m->next_valid, m->next.type);
    if (g_app.mode == MODE_WATCH) {
        if (o.cmd_stop) {
            s_pending.stop = true;
            safety_suspend(&g_app.safety, SUSP_USER_STOP);
        }
        if (o.cmd_pause) s_pending.pause = true;
        // Le passage armé → départ se fait ici, à la réception d'une étape. Avant l'événement « Montre : depart »,
        // pour qu'il ouvre la nouvelle séance du journal.
        if (before == WF_ARMED && g_app.wf.state == WF_STARTING) on_watch_start();
        if (before != g_app.wf.state) app_event("Montre : %s", wf_state_name(g_app.wf.state));
        if (!no_tm && g_app.wf.no_tm) app_event(NO_TM_EVENT);
    }
    learned_t l = take_learned();
    app_unlock();
    keep_learned(&l);
}

// ---------- commandes utilisateur ----------

void control_stop(const char *source)
{
    app_lock();
    s_pending.stop = true;
    s_pending.start = s_pending.speed = s_pending.pause = false;
    s_man.on = false;   // tout de suite : « armer » peut suivre avant le prochain tour de la tâche
    safety_suspend(&g_app.safety, SUSP_USER_STOP);
    bs_clear(&g_app.beltstop);
    runner_abort(&g_app.runner);
    g_app.warning = false;
    // Essai du matériel : l'étape T14 attend le STOP de la page ; tout autre STOP l'interrompt.
    bool keep = g_app.mode == MODE_ESSAI &&
                es_on_user_stop(&g_app.essai, !strcmp(source, "page web"), app_now_ms());
    if (keep) {
        // l'essai continue (mode inchangé)
    } else if (g_app.settings.watch_start) {
        g_app.mode = MODE_WATCH;
        wf_arm(&g_app.wf, app_now_ms());   // il faudra relancer le chrono de la montre
    } else {
        wf_disarm(&g_app.wf);
        g_app.mode = MODE_IDLE;
    }
    app_unlock();
    app_event("STOP (%s)", source);
    tm_stop_now();
}

bool control_start_workout(const char *text, char *err, int err_len)
{
    workout_t w;
    if (!workout_parse(text, &w, err, err_len)) return false;
    app_lock();
    // Une séance suspendue ne commande plus la bande : une nouvelle séance la remplace.
    bool essai = es_active(&g_app.essai);
    bool ota = g_app.ota_busy || g_app.upd || uartlink_ota_receiving();
    bool ok = g_app.tm_ready && !ota && !essai && !wf_controls_belt(&g_app.wf) &&
              (!runner_active(&g_app.runner) || g_app.runner.state == RS_SUSPENDED);
    if (!ok) {
        snprintf(err, (size_t)err_len, "%s", !g_app.tm_ready ? "tapis non connecte" : ota ? "mise a jour en cours" :
                 essai ? "essai du materiel en cours" : "une seance est deja en cours");
    } else {
        wf_disarm(&g_app.wf);
        g_app.mode = MODE_WORKOUT;
        runner_begin(&g_app.runner, &w, app_now_ms());
        history_reset();
        fp_reset_distance(&g_app.fp);
        crs_on_distance_reset(&g_app.course);
    }
    app_unlock();
    if (ok) {
        tm_cmd_request_control();
        app_event("Seance demarree : %d paliers, %lu s", w.n, (unsigned long)workout_total_s(&w));
    }
    return ok;
}

bool control_resume(void)
{
    app_lock();
    uint32_t now = app_now_ms();   // sous verrou : jamais avant une heure déjà notée par une autre tâche
    if (g_app.mode == MODE_ESSAI) {   // l'essai a sa propre reprise (« Continuer »)
        app_unlock();
        return true;
    }
    if (g_app.mode == MODE_WATCH && !wf_resume_user(&g_app.wf, now)) {
        app_unlock();
        app_event("Reprise refusee : tapis non connecte");
        return false;
    }
    if (g_app.mode == MODE_WORKOUT) runner_resume(&g_app.runner, now);
    crs_resume(&g_app.course);
    app_unlock();
    tm_cmd_request_control();
    app_event("Reprise demandee");
    return true;
}

bool control_follow(bool on)
{
    app_lock();
    if (es_active(&g_app.essai)) {
        app_unlock();
        app_event("Refuse : essai du materiel en cours");
        return false;
    }
    if (on && g_app.mode == MODE_WATCH && wf_controls_belt(&g_app.wf)) {
        // Réarmer ferait oublier la course : la pause ou la fin du chrono n'arrêterait plus la bande.
        app_unlock();
        app_event("Suivi de la montre deja en cours");
        return true;
    }
    if (on) {
        if (!runner_active(&g_app.runner)) {
            g_app.mode = MODE_WATCH;
            wf_arm(&g_app.wf, app_now_ms());
            history_reset();
            fp_reset_distance(&g_app.fp);
        crs_on_distance_reset(&g_app.course);
        }
    } else {
        wf_disarm(&g_app.wf);
        if (g_app.mode == MODE_WATCH) g_app.mode = MODE_IDLE;
    }
    app_unlock();
    if (on) tm_cmd_request_control();
    app_event(on ? "Suivi de la montre arme" : "Suivi de la montre desarme");
    return true;
}

// ---------- essai du matériel ----------

static bool kv_on(const char *body, const char *key)
{
    char v[4] = "";
    return prof_form_get(body, key, v, sizeof v) && v[0] == '1';
}

bool control_essai(const char *body, char *msg, int msg_len)
{
    char act[12] = "";
    size_t al = strcspn(body, "&");
    if (al >= sizeof act) al = sizeof act - 1;
    memcpy(act, body, al);
    bool ok = true;
    const char *m = "";
    uint8_t courses = 0;
    app_lock();
    uint32_t now = app_now_ms();   // sous verrou (voir plus haut)
    essai_t *e = &g_app.essai;
    if (es_active(e)) es_on_page(e, now);   // toute action de la page est un signe de vie
    if (!strcmp(act, "start")) {
        es_start_ctx_t c = {
            kv_on(body, "key"), kv_on(body, "nobody"), kv_on(body, "stop"), kv_on(body, "apps"),
            g_app.tm_ready, g_app.tm_speed_cs > 0 && now - g_app.tm_last_data_ms < 3000,
            runner_active(&g_app.runner), wf_controls_belt(&g_app.wf), g_app.ota_busy,
        };
        char p[12] = "tapis";
        prof_form_get(body, "parcours", p, sizeof p);
        courses = !strcmp(p, "tapis") ? ES_C_TAPIS : !strcmp(p, "montre") ? ES_C_MONTRE
                : !strcmp(p, "deux") ? (ES_C_TAPIS | ES_C_MONTRE) : 0;
        m = es_active(e) ? "un essai est deja en cours" : !courses ? "parcours inconnu" : es_check_start(&c);
        ok = m == NULL;
        if (ok) {
            wf_disarm(&g_app.wf);
            g_app.mode = MODE_ESSAI;
            es_start(e, now, courses);
            // Parcours Montre : pas de remise à zéro de la distance du footpod pendant que la montre
            // l'enregistre (le moteur garde son propre point de départ pour M6).
            if (!(courses & ES_C_MONTRE)) fp_reset_distance(&g_app.fp);
            crs_on_distance_reset(&g_app.course);
            if (!g_app.tm_id[0]) tm_make_id();
            m = "essai demarre";
        }
    } else if (!strcmp(act, "answer")) {
        char p[6] = "", c[4] = "", lu[24] = "";
        prof_form_get(body, "p", p, sizeof p);
        prof_form_get(body, "c", c, sizeof c);
        prof_form_get(body, "lu", lu, sizeof lu);
        ok = es_answer(e, (es_prompt_t)atoi(p), (uint8_t)atoi(c), lu, now);
        m = ok ? "reponse notee" : "reponse refusee (question passee ou valeur lue manquante)";
    } else if (!strcmp(act, "skip")) {
        ok = es_skip(e, now);
        m = ok ? "etape passee" : "impossible de passer cette etape maintenant";
    } else if (!strcmp(act, "resume")) {
        ok = es_resume(e, now);
        m = ok ? "essai repris" : "l'essai n'est pas en pause";
    } else if (!strcmp(act, "abort")) {
        bool was = es_active(e);
        es_abort(e, now);
        if (was) s_pending.stop = true;   // même bande à 0 : un départ a pu être envoyé juste avant
        m = was ? "essai abandonne" : "aucun essai en cours";
    } else if (!strcmp(act, "ping")) {
        m = "ok";
    } else {
        ok = false;
        m = "action inconnue";
    }
    app_unlock();
    snprintf(msg, (size_t)msg_len, "%s", m);
    if (ok && !strcmp(act, "start"))
        app_event("Essai du materiel demarre : %s", courses == ES_C_TAPIS ? "tapis" : courses == ES_C_MONTRE ? "montre"
                                                                                       : "tapis puis montre");
    return ok;
}

// Entrées du moteur d'essai (sous verrou).
static es_in_t essai_inputs(uint32_t now)
{
    es_in_t in;
    memset(&in, 0, sizeof in);
    in.tm_ready = g_app.tm_ready;
    in.moving = g_app.tm_connected && g_app.tm_speed_cs > 0 && now - g_app.tm_last_data_ms < 2000;
    in.speed_cs = g_app.tm_speed_cs;
    in.limit_cs = safety_effective_max(&g_app.safety);
    in.range_known = g_app.range_known;
    in.vmin_cs = g_app.range.min_cs;
    in.vmax_cs = g_app.range.max_cs;
    in.vstep_cs = g_app.range.step_cs;
    in.feat_known = g_app.feat_known;
    in.feat_machine = g_app.feat.machine;
    in.feat_target = g_app.feat.target;
    in.irange_known = g_app.irange_known;
    in.imin_dp = g_app.irange.min_dp;
    in.imax_dp = g_app.irange.max_dp;
    in.istep_dp = g_app.irange.step_dp;
    in.incline_ok = g_app.incline_ok;
    in.fp_conn = g_app.watch_connected;
    in.fp_sub = g_app.watch_subscribed;
    in.w_hr = g_app.hr_bpm && now - g_app.hr_last_ms < 5000;
    in.w_hr_bpm = in.w_hr ? g_app.hr_bpm : 0;
    in.fp_dist_dm = fp_distance_dm(&g_app.fp);
    in.fp_speed_cs = fp_speed_cs(&g_app.fp);
    in.steps = g_app.step_msgs;
    in.w_ident = g_app.w_ident_ok;
    return in;
}

void control_manual_arm(void)
{
    app_lock();
    if (g_app.mode == MODE_IDLE || g_app.mode == MODE_MANUAL) {
        // Un départ demandé avant un STOP, un geste à la console ou une coupure ne vaut plus.
        if (g_app.mode != MODE_MANUAL || g_app.safety.suspended) s_man.on = false;
        g_app.mode = MODE_MANUAL;
        safety_resume(&g_app.safety);
    }
    app_unlock();
    tm_cmd_request_control();
    app_event("Commande manuelle armee");
}

static void manual_wait(bool start, uint16_t cs)
{
    s_man.start = start || (s_man.on && s_man.start);
    s_man.cs = cs;
    s_man.t0 = app_now_ms();
    s_man.on = true;
}

void control_manual_start(void)
{
    app_lock();
    bool ready = g_app.tm_ready;
    bool ok = ready && g_app.mode == MODE_MANUAL && !g_app.safety.suspended;
    if (ok) manual_wait(true, 0);
    app_unlock();
    if (ok) app_event("Depart dans 5 s");
    else app_event(ready ? "Refuse : taper « armer » d'abord" : "Refuse : tapis non connecte");
}

void control_manual_speed(uint16_t cs)
{
    app_lock();
    bool ready = g_app.tm_ready;
    bool ok = ready && g_app.mode == MODE_MANUAL && !g_app.safety.suspended;
    uint16_t v = safety_clamp_speed(&g_app.safety, cs);
    bool wait = ok && ((s_man.on && s_man.start) || safety_requires_warning(g_app.tm_speed_cs, v));
    if (wait) manual_wait(false, v);
    else if (ok) s_man.on = false;
    app_unlock();
    if (!ready) {
        app_event("Refuse : tapis non connecte");
        return;
    }
    if (!ok) {
        app_event("Refuse : commande suspendue (%s)", safety_reason_name(g_app.safety.reason));
        return;
    }
    if (v != cs) app_event("Consigne ramenee a %u.%02u km/h", v / 100, v % 100);
    if (wait) app_event("Vitesse %u.%02u km/h dans 5 s", v / 100, v % 100);
    else tm_cmd_speed(v);
}

void control_set_settings(const void *p)
{
    const settings_t *s = p;
    app_lock();
    g_app.settings = *s;
    apply_profile();
    if (s->watch_start && g_app.mode == MODE_IDLE) {
        g_app.mode = MODE_WATCH;
        wf_arm(&g_app.wf, app_now_ms());
    }
    settings_save(s);
    app_unlock();
    app_event("Reglages enregistres (limite %u.%02u km/h)", s->user_limit_cs / 100, s->user_limit_cs % 100);
}

bool control_course_load(const char *body, char *err, int err_len)
{
    static crs_profile_t p;   // 2 Ko : hors pile (une seule tâche appelle)
    bool clear = !body || !*body;
    if (!clear && !crs_parse(body, &p, err, (size_t)err_len)) return false;
    app_lock();
    if (clear) crs_unload(&g_app.course);
    else crs_load(&g_app.course, &p, (float)fp_distance_dm(&g_app.fp) / 10.0f);
    app_unlock();
    course_store_save_profile(clear ? NULL : &p);
    if (clear) app_event("Parcours retire");
    else app_event("Parcours charge : %lu m (troncons de %u m)", (unsigned long)p.n * p.step_m, p.step_m);
    return true;
}

void control_course_params(const crs_params_t *par, bool set_pos, uint32_t pos_m)
{
    app_lock();
    crs_set_params(&g_app.course, par);
    if (set_pos) crs_set_position(&g_app.course, (float)fp_distance_dm(&g_app.fp) / 10.0f, pos_m);
    crs_params_t saved = g_app.course.par;
    app_unlock();
    course_store_save_params(&saved);
    if (set_pos) app_event("Parcours : position recalee a %lu m", (unsigned long)pos_m);
    else app_event("Parcours : %s, intensite %u %%, max %d.%d %%", saved.enabled ? "inclinaison suivie" : "inclinaison non suivie",
                   saved.scale_pc, saved.max_dp / 10, saved.max_dp % 10);
}

bool control_can_update(char *why, int len)
{
    app_lock();
    uint32_t now = app_now_ms();
    bool moving = g_app.tm_speed_cs > 0 && (now - g_app.tm_last_data_ms) < 3000;
    bool session = runner_active(&g_app.runner) || wf_controls_belt(&g_app.wf);
    bool essai = es_active(&g_app.essai);
    app_unlock();
    if (moving) snprintf(why, (size_t)len, "la bande tourne");
    else if (essai) snprintf(why, (size_t)len, "essai du materiel en cours");
    else if (session) snprintf(why, (size_t)len, "une seance est en cours");
    else return true;
    return false;
}

static void factory_task(void *arg)
{
    vTaskDelay(pdMS_TO_TICKS(1000));   // laisse partir la réponse (page ou console)
    esp_err_t e = nvs_flash_erase();
    ESP_LOGW(TAG, "remise a zero : NVS effacee (%s), redemarrage", esp_err_to_name(e));
    vTaskDelay(pdMS_TO_TICKS(100));
    esp_restart();
}

#define UPD_SILENT_MS 15000   // plus de nouvelles du relais
#define UPD_GRACE_MS 2000     // un HELLO parti juste avant le début ne l'annule pas

bool control_updating(void)
{
    app_lock();
    bool u = g_app.upd;
    app_unlock();
    return u;
}

bool control_update_begin(char *why, int len)
{
    xSemaphoreTakeRecursive(s_upd_lock, portMAX_DELAY);
    app_lock();
    if (!control_can_update(why, len)) {
        app_unlock();
        xSemaphoreGiveRecursive(s_upd_lock);
        return false;
    }
    bool was = g_app.upd;
    g_app.upd = true;
    s_upd_lost = false;
    g_app.upd_seen_ms = app_now_ms();
    if (!was) g_app.upd_t0 = g_app.upd_seen_ms;
    app_unlock();
    if (!was) app_event("Mise a jour : liaisons avec le tapis et la montre coupees");
    ble_set_quiet(true);
    xSemaphoreGiveRecursive(s_upd_lock);
    return true;
}

static bool update_transfer(void) { return uartlink_ota_receiving() || uartlink_ota_sending(); }

// Sous s_upd_lock.
static void update_end(const char *why)
{
    app_lock();
    bool was = g_app.upd;
    g_app.upd = false;
    app_unlock();
    if (!was) return;
    app_event("Fin de la mise a jour (%s) : Bluetooth remis en marche", why);
    ble_set_quiet(false);
}

void control_update_seen(bool updating)
{
    xSemaphoreTakeRecursive(s_upd_lock, portMAX_DELAY);
    if (!updating) s_upd_lost = false;
    // Fil rebranché avant la fin : mêmes contrôles qu'au début, refusé si la bande est repartie entre-temps.
    char why[48];
    if (updating && s_upd_lost) control_update_begin(why, sizeof why);
    app_lock();
    uint32_t now = app_now_ms();
    if (updating) g_app.upd_seen_ms = now;
    bool end = g_app.upd && !updating && !g_app.ota_busy && now - g_app.upd_t0 > UPD_GRACE_MS;
    app_unlock();
    if (end && !update_transfer()) update_end("relais");
    xSemaphoreGiveRecursive(s_upd_lock);
}

void control_update_tick(uint32_t now)
{
    xSemaphoreTakeRecursive(s_upd_lock, portMAX_DELAY);
    bool transfer = update_transfer();
    app_lock();
    if (transfer || g_app.ota_busy) g_app.upd_seen_ms = now;
    bool end = g_app.upd && (int32_t)(now - g_app.upd_seen_ms) > UPD_SILENT_MS;
    app_unlock();
    if (end) {
        update_end("relais muet");
        s_upd_lost = true;
    }
    xSemaphoreGiveRecursive(s_upd_lock);
}

bool control_factory_reset(const char *source, char *why, int len)
{
    static bool started;
    if (started) {
        snprintf(why, (size_t)len, "remise a zero deja en cours");
        return true;
    }
    app_lock();
    bool ota = g_app.ota_busy || g_app.upd;
    app_unlock();
    if (ota || uartlink_ota_receiving() || uartlink_ota_sending()) {
        snprintf(why, (size_t)len, "mise a jour en cours");
        return false;
    }
    if (!control_can_update(why, len)) return false;
    started = true;
    app_event("Remise a zero complete (%s) : redemarrage", source);
    snprintf(why, (size_t)len, "carte principale remise a zero, redemarrage");
    xTaskCreate(factory_task, "usine", 3072, NULL, 2, NULL);
    return true;
}

// ---------- tâche de contrôle ----------

static void apply(bool start, bool stop, bool pause, bool speed, uint16_t cs, bool incl, int16_t incl_dp)
{
    if (stop) tm_stop_now();
    if (pause) tm_cmd_pause();
    if (start) tm_cmd_start();
    if (speed) tm_cmd_speed(cs);
    if (incl && !stop && !pause) tm_cmd_incline(incl_dp);
}

// Journal de la régulation FC (séance web ou suivi montre) : une ligne à chaque bilan (30 s).
static void log_hrreg(const hrreg_t *h)
{
    static uint32_t logged_corr_ms;
    if (h->active && h->last_corr_ms != logged_corr_ms && h->last_avg) {
        logged_corr_ms = h->last_corr_ms;
        app_event("FC moy %u (cible %u) : %+d x 0.1 -> %u.%02u km/h", h->last_avg, h->p.target_bpm,
                  h->last_change_steps, h->speed_cs / 100, h->speed_cs % 100);
    }
}

// Objectif de FC du moment, pour le graphique de la page : fourchette de l'étape de la montre, ou cible seule d'une
// séance web (ses bornes min / max sont des vitesses).
static void hist_goal(hist_point_t *p)
{
    const watchfollow_t *w = &g_app.wf;
    const runner_t *r = &g_app.runner;
    if (g_app.mode == MODE_WATCH && w->hr_step && w->state != WF_DISARMED && w->state != WF_ARMED && w->state != WF_DONE) {
        p->hr_lo = (uint8_t)(w->msg.cur.lo > 255 ? 255 : w->msg.cur.lo);
        p->hr_hi = (uint8_t)(w->msg.cur.hi > 255 ? 255 : w->msg.cur.hi);
        if (p->hr_hi < p->hr_lo) p->hr_hi = p->hr_lo;
    } else if (g_app.mode == MODE_WORKOUT && runner_active(r) && r->w.steps[r->idx].kind == WK_HR) {
        p->hr_lo = p->hr_hi = r->w.steps[r->idx].hr_bpm;
    }
}

static void task(void *arg)
{
    gpio_config_t io = {.pin_bit_mask = 1ULL << BOOT_GPIO, .mode = GPIO_MODE_INPUT, .pull_up_en = 1};
    gpio_config(&io);
    int boot_cnt = 0;
    uint32_t last_fp = 0, last_hist = 0;
    bool marked_valid = false;
    TickType_t wake = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(TICK_MS));
        // Bouton BOOT = STOP
        if (gpio_get_level(BOOT_GPIO) == 0) {
            if (++boot_cnt == 2) control_stop("bouton BOOT");
        } else {
            boot_cnt = 0;
        }

        bool start = false, stop = false, pause = false, speed = false;
        bool es_ctrl = false, es_disc = false, es_incl = false;
        int16_t es_incl_dp = 0;
        uint16_t cs = 0;
        bool do_fp = false;
        uint16_t fp_speed = 0;
        uint8_t fp_cad = 0;
        uint32_t fp_dist = 0;

        learned_t learned = {0};
        app_lock();
        uint32_t now = app_now_ms();   // sous verrou (voir plus haut)
        fp_tick(&g_app.fp, now);
        if (g_app.watch_switched && !tm_speed_queued()) g_app.watch_switched = false;
        g_app.warning = false;

        // Mise à jour de cette carte en cours : elle va redémarrer, la bande ne doit pas partir.
        bool ota_rx = uartlink_ota_receiving();
        if (ota_rx && (g_app.wf.state == WF_STARTING || g_app.wf.state == WF_RESUMING)) {
            app_event("Depart refuse : mise a jour en cours");
            if (g_app.wf.state == WF_STARTING) wf_arm(&g_app.wf, now);
            else wf_on_link_lost(&g_app.wf, now);
        }
        if (g_app.mode != MODE_MANUAL || g_app.safety.suspended) s_man.on = false;

        if (g_app.mode == MODE_MANUAL && s_man.on) {
            uint32_t el = now - s_man.t0;
            if (el >= SAFETY_WARN_MS) {
                s_man.on = false;
                start = s_man.start;
                cs = safety_clamp_speed(&g_app.safety, s_man.cs);
                speed = cs > 0;
            } else {
                g_app.warning = true;
                g_app.warning_left_ms = SAFETY_WARN_MS - el;
                g_app.warning_cs = s_man.cs ? s_man.cs : safety_clamp_speed(&g_app.safety, 1);
            }
        } else if (g_app.mode == MODE_WORKOUT) {
            runner_out_t o;
            runner_tick(&g_app.runner, &g_app.safety, now, &o);
            start = o.cmd_start;
            stop = o.cmd_stop;
            speed = o.cmd_speed;
            cs = o.speed_cs;
            g_app.warning = o.warning;
            g_app.warning_left_ms = o.warning_left_ms;
            g_app.warning_cs = o.warning_cs;
            log_hrreg(&g_app.runner.hr);
            if (o.cmd_stop) {
                app_event("Seance terminee");
                g_app.mode = g_app.settings.watch_start ? MODE_WATCH : MODE_IDLE;
                if (g_app.mode == MODE_WATCH) wf_arm(&g_app.wf, now);
            }
        } else if (g_app.mode == MODE_WATCH) {
            wf_out_t o;
            wf_state_t before = g_app.wf.state;
            bool no_tm = g_app.wf.no_tm;
            wf_set_incline(&g_app.wf, g_app.tm_incline_dp);
            wf_set_tm(&g_app.wf, g_app.tm_ready);
            wf_tick(&g_app.wf, &g_app.safety, (float)fp_distance_dm(&g_app.fp) / 10.0f, fp_speed_cs(&g_app.fp), now, &o);
            learned = take_learned();   // allure stable : sans attendre la prochaine étape reçue
            start = o.cmd_start;
            stop = o.cmd_stop;
            pause = o.cmd_pause;
            speed = o.cmd_speed;
            cs = o.speed_cs;
            g_app.warning = o.warning;
            g_app.warning_left_ms = o.warning_left_ms;
            g_app.warning_cs = o.warning_cs;
            log_hrreg(&g_app.wf.hr);
            if (before != g_app.wf.state) app_event("Montre : %s", wf_state_name(g_app.wf.state));
            if (!no_tm && g_app.wf.no_tm) app_event(NO_TM_EVENT);
            if (before == WF_ARMED && g_app.wf.state == WF_STARTING) on_watch_start();   // au cas où
        } else if (g_app.mode == MODE_ESSAI) {
            essai_t *e = &g_app.essai;
            es_in_t in = essai_inputs(now);
            es_out_t o;
            es_step_t step = e->step;
            es_state_t st = e->state;
            es_tick(e, &in, now, &o);
            start = o.cmd_start;
            stop = o.cmd_stop;
            pause = o.cmd_pause;
            speed = o.cmd_speed;
            cs = safety_clamp_speed(&g_app.safety, o.speed_cs);   // déjà sous 4 km/h et la limite
            es_ctrl = o.cmd_ctrl;
            es_disc = o.cmd_disconnect;
            es_incl = o.cmd_incline;
            es_incl_dp = o.incline_dp;
            // Les gestes console attendus par une étape (« + », Stop, Start, clé) suspendent la commande
            // dans safety ; pendant l'essai c'est le moteur qui les juge (inattendu → interruption,
            // bande arrêtée). Ses consignes suivantes, toujours sous 4 km/h et précédées de l'alerte
            // pour une hausse, lèvent donc la suspension. Un STOP (page hors T14, BOOT) termine l'essai.
            if (speed && e->state == ES_RUN && g_app.safety.suspended) safety_resume(&g_app.safety);
            g_app.warning = o.warning;
            g_app.warning_left_ms = o.warning_left_ms;
            g_app.warning_cs = o.warning_cs;
            if (e->state == ES_RUN && step != e->step) app_event("Essai : etape T%d", (int)e->step + 1);
            if (e->state != st) {
                if (e->state == ES_PAUSED) app_event("Essai en pause : %s (bande arretee)", es_reason_name(e->reason));
                else if (e->state == ES_DONE)
                    app_event("Essai %s%s%s", es_end_name(e->end), e->reason ? " : " : "", es_reason_name(e->reason));
            }
            if (!es_active(e)) essai_leave(now);   // les résultats restent pour la page
        }

        hr_check_tick(now);

        // Actions venues d'autres tâches (fin d'entraînement, pause montre).
        stop |= s_pending.stop;
        pause |= s_pending.pause;
        memset(&s_pending, 0, sizeof s_pending);

        if (start) {
            safety_resume(&g_app.safety);   // départ/reprise après alerte = action explicite
            bs_clear(&g_app.beltstop);
        }
        if (g_app.safety.suspended && !start) speed = false;   // jamais de consigne en suspension
        if (stop) {
            start = false;
            speed = false;
        }
        if (start && (!g_app.tm_ready || ota_rx)) {
            // Rien n'est parti : séance et suivi reviennent en attente, sinon ils croiraient la bande à leur
            // vitesse et une hausse partirait sans alerte.
            start = speed = false;
            safety_suspend(&g_app.safety, SUSP_LINK_LOST);
            if (g_app.mode == MODE_WORKOUT) runner_suspend(&g_app.runner, now);
            if (g_app.mode == MODE_WATCH) wf_on_link_lost(&g_app.wf, now);
            app_event(ota_rx ? "Depart annule : mise a jour en cours" : "Depart annule : tapis pas pret");
        }

        // La dernière consigne a-t-elle été appliquée ? Sinon renvoi, puis suspension.
        // (Pendant l'essai, le moteur vérifie lui-même la vitesse rapportée.)
        if (g_app.safety.suspended || stop || pause || !g_app.tm_ready || g_app.mode == MODE_ESSAI) {
            cc_cancel(&g_app.cmdcheck);   // console, STOP ou liaison : on ne renvoie rien
        } else if (!speed) {
            bool fresh = now - g_app.tm_last_data_ms < 2000;
            switch (cc_check(&g_app.cmdcheck, g_app.tm_speed_cs, fresh, now)) {
            case CC_RESEND:
                app_event("Consigne %u.%02u non appliquee (tapis a %u.%02u) : renvoi %u/%u", g_app.cmdcheck.cs / 100,
                          g_app.cmdcheck.cs % 100, g_app.tm_speed_cs / 100, g_app.tm_speed_cs % 100,
                          g_app.cmdcheck.retries, CC_RETRIES);
                tm_cmd_speed(g_app.cmdcheck.cs);
                break;
            case CC_FAIL:
                app_event("Consigne %u.%02u toujours non appliquee : commande suspendue", g_app.cmdcheck.cs / 100,
                          g_app.cmdcheck.cs % 100);
                safety_suspend(&g_app.safety, SUSP_CMD_NOT_APPLIED);
                if (g_app.mode == MODE_WORKOUT) runner_suspend(&g_app.runner, now);
                if (g_app.mode == MODE_WATCH) wf_on_console(&g_app.wf, SEV_CONSOLE_SPEED, g_app.tm_speed_cs, now);
                break;
            default:
                break;
            }
        }

        // Parcours : inclinaison d'après le profil, sur la distance de la bande.
        crs_out_t co;
        bool moving = g_app.tm_speed_cs > 0 && now - g_app.tm_last_data_ms < 2000 && fp_speed_cs(&g_app.fp) > 0;
        bool can_incl = g_app.tm_ready && g_app.incline_ok && !g_app.ota_busy && !stop && !pause &&
                        g_app.mode != MODE_ESSAI;   // l'essai commande lui-même l'inclinaison
        crs_tick(&g_app.course, (float)fp_distance_dm(&g_app.fp) / 10.0f, fp_speed_cs(&g_app.fp), moving, can_incl, now, &co);
        static bool done_logged;
        if (g_app.course.done && !done_logged) app_event("Parcours termine : retour a plat");
        done_logged = g_app.course.done;

        if (now - last_fp >= 1000) {
            last_fp = now;
            do_fp = true;
            fp_speed = fp_speed_cs(&g_app.fp);
            fp_cad = fp_cadence_spm(fp_speed);
            fp_dist = fp_distance_dm(&g_app.fp);
        }

        bool active = runner_active(&g_app.runner) || wf_controls_belt(&g_app.wf) || fp_speed_cs(&g_app.fp) > 0;
        if (active && now - last_hist >= 2000) {
            last_hist = now;
            hist_point_t p = {now / 1000, fp_speed_cs(&g_app.fp), g_app.last_cmd_cs,
                              (now - g_app.hr_last_ms) < 5000 ? g_app.hr_bpm : 0, 0, 0};
            hist_goal(&p);
            history_add(&p);
        }
        app_unlock();

        if (es_ctrl) tm_cmd_request_control();
        apply(start, stop, pause, speed, cs, co.cmd, co.incline_dp);
        if (es_incl && !stop && !pause) tm_cmd_incline(es_incl_dp);
        if (es_disc) tm_force_disconnect();
        tm_pump(app_now_ms());
        hr_tick(app_now_ms());
        if (do_fp) fp_notify(fp_speed, fp_cad, fp_dist);
        static uint32_t last_retry;
        if (s_prof_unsaved && now - last_retry > 60000) {
            last_retry = now;
            save_profiles();
        }
        keep_learned(&learned);

        // Nouvelle image validée après 20 s de fonctionnement (sinon retour arrière).
        if (!marked_valid && now > 20000) {
            marked_valid = true;
            const esp_partition_t *run = esp_ota_get_running_partition();
            esp_ota_img_states_t st;
            if (esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY) {
                esp_ota_mark_app_valid_cancel_rollback();
                app_event("Nouvelle version validee");
            }
        }
    }
}

void control_start_task(void)
{
    xTaskCreate(task, "control", 6144, NULL, 6, NULL);
}

// ---------- cohérence de la FC (alerte seulement, sous verrou, 1 fois par seconde) ----------

#define HR_ODD_SPEED_CS 600    // bande à 6 km/h ou plus…
#define HR_ODD_BPM      75     // …depuis 3 min, et FC encore au repos : elle vient sans doute d'une autre montre
#define HR_ODD_MS       180000

static void hr_check_tick(uint32_t now)
{
    static uint32_t last, fast_since;
    static bool warned;
    if (now - last < 1000) return;
    last = now;
    bool running = (g_app.mode == MODE_WATCH && g_app.wf.state == WF_RUNNING) ||
                   (g_app.mode == MODE_WORKOUT && g_app.runner.state == RS_RUNNING);
    bool fast = running && fp_speed_cs(&g_app.fp) >= HR_ODD_SPEED_CS;
    if (!running) warned = false;
    if (!fast) fast_since = now;
    bool fresh = now - g_app.hr_last_ms < 5000 && g_app.hr_bpm > 0;
    if (fast && fresh && g_app.hr_bpm < HR_ODD_BPM && now - fast_since > HR_ODD_MS && !warned) {
        warned = true;
        app_event("FC incoherente : %u bpm apres 3 min a %u.%u km/h ; la FC vient-elle d'une autre montre ?",
                  g_app.hr_bpm, fp_speed_cs(&g_app.fp) / 100, (fp_speed_cs(&g_app.fp) % 100) / 10);
    }
}

// ---------- profils : actions de la page ----------

bool control_profile_edit(const char *id, const char *name, uint16_t limit_cs, uint16_t open_cs, uint16_t hr_min_cs,
                          uint16_t hr_max_cs, char *msg, int n)
{
    app_lock();
    int i = prof_find(&g_app.profiles, id);
    bool ok = false;
    if (i < 0) {
        snprintf(msg, n, "profil inconnu");
    } else {
        profile_t p = g_app.profiles.p[i];
        if (!prof_set_values(&p, limit_cs, open_cs, hr_min_cs, hr_max_cs)) {
            snprintf(msg, n, "valeurs hors limites");
        } else if (name && name[0] && !prof_set_name(&p, name)) {
            snprintf(msg, n, "nom invalide");
        } else {
            g_app.profiles.p[i] = p;
            if (i == g_app.prof_active) apply_profile();
            else g_app.prof_rev++;
            snprintf(msg, n, "profil enregistre");
            ok = true;
        }
    }
    app_unlock();
    return ok && save_profiles_msg(msg, n);
}

bool control_profile_unlearn(const char *id, char *msg, int n)
{
    app_lock();
    int i = prof_find(&g_app.profiles, id);
    if (i >= 0) {
        hrl_clear(&g_app.profiles.p[i].learn);
        if (i == g_app.prof_active) apply_profile();
        else g_app.prof_rev++;
    }
    app_unlock();
    snprintf(msg, n, i >= 0 ? "vitesses apprises oubliees" : "profil inconnu");
    return i >= 0 && save_profiles_msg(msg, n);
}

bool control_profile_delete(const char *id, char *msg, int n)
{
    app_lock();
    int i = prof_find(&g_app.profiles, id);
    if (i >= 0) {
        if (!strcmp(g_app.prof_lock, id)) g_app.prof_lock[0] = 0;
        prof_remove(&g_app.profiles, i);
        if (g_app.prof_active == i) g_app.prof_active = -1;
        else if (g_app.prof_active > i) g_app.prof_active--;
        apply_profile();   // profil actif supprimé : réglages du boîtier
    }
    app_unlock();
    snprintf(msg, n, i >= 0 ? "profil supprime (recree a la prochaine connexion de cette montre)" : "profil inconnu");
    return i >= 0 && save_profiles_msg(msg, n);
}

// Montre suivie : id d'un profil, ou vide pour « la première connectée ». Refusé si la bande suit
// déjà une autre montre (le suivi perdrait ses étapes en pleine course).
bool control_profile_lock(const char *id, char *msg, int n)
{
    bool ok = false, refuse = false;
    app_lock();
    if (id[0] && prof_find(&g_app.profiles, id) < 0) {
        snprintf(msg, n, "profil inconnu");
    } else if (id[0] && wf_controls_belt(&g_app.wf) && g_app.mode == MODE_WATCH && strcmp(g_app.w_id, id) != 0) {
        snprintf(msg, n, "refuse : la bande suit une autre montre (arretez d'abord)");
    } else {
        snprintf(g_app.prof_lock, sizeof g_app.prof_lock, "%s", id);
        g_app.w_foreign = id[0] && g_app.w_id_src == 1 && strcmp(g_app.w_id, id) != 0;
        refuse = g_app.w_foreign;
        g_app.prof_rev++;
        snprintf(msg, n, id[0] ? "montre suivie choisie" : "montre suivie : la premiere connectee");
        ok = true;
    }
    app_unlock();
    if (refuse) refuse_field();
    return ok && save_profiles_msg(msg, n);
}

// Vitesses d'un profil (lim, open, hrmin, hrmax) : entiers de 0 à 65535, vide ou absent = 0. false si l'une
// est illisible ou trop grande (65536 ne doit pas devenir 0, « limite du boîtier »).
static bool kv_speeds(const char *body, uint16_t v[4], char *msg, int n)
{
    static const char *const key[4] = {"lim", "open", "hrmin", "hrmax"};
    for (int i = 0; i < 4; i++) {
        char t[12] = "";
        prof_form_get(body, key[i], t, sizeof t);
        if (!prof_parse_cs(t, &v[i])) {
            snprintf(msg, n, "valeurs hors limites");
            return false;
        }
    }
    return true;
}

// Page : op=edit|unlearn|del|lock, id=m-…, puis pour edit : name, lim (0 : limite du boîtier),
// open, hrmin, hrmax en centièmes de km/h.
// Restauration : profil recréé ou remplacé tel qu'il était dans la sauvegarde (vitesses apprises comprises).
static bool control_profile_put(const char *id, const char *name, uint16_t limit_cs, uint16_t open_cs,
                                uint16_t hr_min_cs, uint16_t hr_max_cs, const char *learn, char *msg, int n)
{
    profile_t v = {0};
    if (!prof_set_values(&v, limit_cs, open_cs, hr_min_cs, hr_max_cs) || !prof_set_name(&v, name) ||
        !hrl_parse(&v.learn, learn)) {
        snprintf(msg, n, "profil illisible");
        return false;
    }
    app_lock();
    char act[PROF_ID_LEN] = "";
    if (g_app.prof_active >= 0 && g_app.prof_active < g_app.profiles.n)
        memcpy(act, g_app.profiles.p[g_app.prof_active].id, sizeof act);
    prof_defaults_t d = {open_cs, hr_min_cs, hr_max_cs};
    bool created = false;
    char evicted[PROF_NAME_MAX + 1] = "";
    int i = prof_use(&g_app.profiles, id, v.name, &d, &created, evicted);
    bool ok = i >= 0;
    if (ok) {
        profile_t *p = &g_app.profiles.p[i];
        prof_set_values(p, limit_cs, open_cs, hr_min_cs, hr_max_cs);
        prof_set_name(p, v.name);
        p->learn = v.learn;
        g_app.prof_active = act[0] ? prof_find(&g_app.profiles, act) : -1;
        if (i == g_app.prof_active || (act[0] && g_app.prof_active < 0)) apply_profile();   // ou actif évincé : boîtier
        else g_app.prof_rev++;
        // Montre suivie dont le profil vient d'être évincé : comme une suppression, sinon plus aucune ne passerait.
        if (g_app.prof_lock[0] && prof_find(&g_app.profiles, g_app.prof_lock) < 0) {
            g_app.prof_lock[0] = 0;
            g_app.w_foreign = false;
        }
        snprintf(msg, n, "profil restaure");
    } else {
        snprintf(msg, n, "profil non restaure");
    }
    app_unlock();
    return ok && save_profiles_msg(msg, n);
}

// Restauration avec le même sel : seuls les profils de la sauvegarde restent (ids = « m-…,m-… », vide : aucun).
// Fait ici, sur la vraie table : la copie du relais peut être en retard.
static bool control_profile_keep(const char *ids, char *msg, int n)
{
    int gone = 0;
    app_lock();
    for (int i = g_app.profiles.n - 1; i >= 0; i--) {
        if (prof_listed(ids, g_app.profiles.p[i].id)) continue;
        if (!strcmp(g_app.prof_lock, g_app.profiles.p[i].id)) {
            g_app.prof_lock[0] = 0;
            g_app.w_foreign = false;
        }
        prof_remove(&g_app.profiles, i);
        if (g_app.prof_active == i) g_app.prof_active = -1;
        else if (g_app.prof_active > i) g_app.prof_active--;
        gone++;
    }
    if (gone) apply_profile();   // profil actif retiré : réglages du boîtier
    app_unlock();
    snprintf(msg, n, "%d profil(s) retire(s)", gone);
    return (!gone && !s_prof_unsaved) || save_profiles_msg(msg, n);   // rien à retirer, mais flash en retard : réessayé
}

static int hexval(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

// Écriture dans cet ordre : table et montre suivie vidées, puis sel. Coupure entre les deux : des profils à
// remettre, jamais une montre suivie calculée avec l'ancien sel (plus aucune montre ne passerait).
// La table en mémoire est vidée sous le même verrou : un autre enregistrement ne peut pas remettre l'ancienne.
static bool __attribute__((noinline)) store_new_salt(const uint8_t salt[16])
{
    profiles_t empty;
    prof_init(&empty);
    xSemaphoreTake(s_save_lock, portMAX_DELAY);
    bool ok = profiles_save(&empty, "") && ident_set_salt(salt);
    if (ok) {
        app_lock();
        prof_init(&g_app.profiles);
        g_app.prof_active = -1;
        g_app.prof_lock[0] = 0;
        s_followed[0] = 0;
        tm_make_id();      // identifiant du tapis (rapports d'essai) : même sel
        watch_make_id();   // identifiant recalculé avec le sel restauré (profil retrouvé au prochain IDENT, 10 s)
        g_app.w_foreign = false;
        apply_profile();
        app_unlock();
    }
    xSemaphoreGive(s_save_lock);
    if (!ok) save_profiles();   // ancien sel gardé : les profils en mémoire sont remis en flash
    return ok;
}

// Sel d'identification : lu pour la sauvegarde (msg = 32 chiffres hexa), remis à la restauration.
// Un sel différent rend les profils présents inutilisables (identifiants calculés avec l'ancien) :
// ils sont effacés, ceux de la sauvegarde suivent.
static bool control_profile_salt(const char *set, char *msg, int n)
{
    uint8_t s[16];
    if (!set[0]) {
        ident_salt(s);
        int k = 0;
        for (int i = 0; i < 16 && k + 2 < n; i++) k += snprintf(msg + k, (size_t)(n - k), "%02x", s[i]);
        return true;
    }
    for (int i = 0; i < 16; i++) {
        int h = hexval(set[2 * i]), l = h < 0 ? -1 : hexval(set[2 * i + 1]);
        if (h < 0 || l < 0) {
            snprintf(msg, n, "sel illisible");
            return false;
        }
        s[i] = (uint8_t)(h << 4 | l);
    }
    if (set[32]) {
        snprintf(msg, n, "sel illisible");
        return false;
    }
    uint8_t cur[16];
    ident_salt(cur);
    if (!memcmp(cur, s, 16)) {
        snprintf(msg, n, "sel identique");   // texte lu par la page (bkRestore)
        return true;
    }
    app_lock();
    bool busy = wf_controls_belt(&g_app.wf) && g_app.mode == MODE_WATCH;
    app_unlock();
    if (busy || !store_new_salt(s)) {
        snprintf(msg, n, busy ? "refuse : la bande suit une montre" : "sel non enregistre");
        return false;
    }
    app_event("Sel d'identification restaure : profils remplaces par ceux de la sauvegarde");
    snprintf(msg, n, "sel restaure");
    save_profiles();   // déjà vidés en flash (store_new_salt) ; un échec est noté au journal et réessayé
    return true;       // le sel est en place : la page doit envoyer les profils
}

bool control_profile(const char *body, char *msg, int n)
{
    char op[10] = "", id[PROF_ID_LEN + 2] = "";
    prof_form_get(body, "op", op, sizeof op);
    prof_form_get(body, "id", id, sizeof id);
    if (!strcmp(op, "salt")) {
        char set[40] = "";
        prof_form_get(body, "set", set, sizeof set);
        return control_profile_salt(set, msg, n);
    }
    if (!strcmp(op, "keep")) {
        char ids[PROF_MAX * PROF_ID_LEN + 2] = "";
        if (!prof_form_get(body, "ids", ids, sizeof ids) || strlen(ids) >= PROF_MAX * PROF_ID_LEN) {   // absente ou coupée
            snprintf(msg, n, "liste illisible");
            return false;
        }
        return control_profile_keep(ids, msg, n);
    }
    if (id[0] && !prof_is_watch_id(id)) {
        snprintf(msg, n, "profil inconnu");
        return false;
    }
    if (!strcmp(op, "lock")) return control_profile_lock(id, msg, n);
    if (!id[0]) {
        snprintf(msg, n, "profil inconnu");
        return false;
    }
    if (!strcmp(op, "unlearn")) return control_profile_unlearn(id, msg, n);
    if (!strcmp(op, "del")) return control_profile_delete(id, msg, n);
    if (!strcmp(op, "put")) {
        char name[3 * PROF_NAME_MAX + 1] = "", learn[96] = "";
        uint16_t v[4];
        prof_form_get(body, "name", name, sizeof name);
        prof_form_get(body, "k", learn, sizeof learn);
        return kv_speeds(body, v, msg, n) && control_profile_put(id, name, v[0], v[1], v[2], v[3], learn, msg, n);
    }
    if (!strcmp(op, "edit")) {
        char name[3 * PROF_NAME_MAX + 1] = "";
        uint16_t v[4];
        prof_form_get(body, "name", name, sizeof name);
        return kv_speeds(body, v, msg, n) && control_profile_edit(id, name, v[0], v[1], v[2], v[3], msg, n);
    }
    snprintf(msg, n, "action inconnue");
    return false;
}

// Profils en JSON pour la page (servis par le relais) : jamais l'empreinte de la montre, seulement
// l'identifiant salé, déjà dans le rapport d'essai.
int control_profiles_json(char *b, size_t bn, uint16_t *rev)
{
    app_lock();
    const profiles_t *t = &g_app.profiles;
    *rev = g_app.prof_rev;
    int k = snprintf(b, bn, "{\"rev\":%u,\"act\":\"%s\",\"lock\":\"%s\",\"cur\":\"%s\",\"fgn\":%d,\"box\":%u,\"l\":[",
                     g_app.prof_rev, g_app.prof_active >= 0 ? t->p[g_app.prof_active].id : "", g_app.prof_lock,
                     g_app.w_id_src == 1 ? g_app.w_id : "", g_app.w_foreign, g_app.settings.user_limit_cs);
    for (int i = 0; i < t->n && k > 0 && (size_t)k < bn - 200; i++) {
        const profile_t *p = &t->p[i];
        k += snprintf(b + k, bn - (size_t)k, "%s{\"id\":\"%s\",\"n\":\"%s\",\"lim\":%u,\"o\":%u,\"a\":%u,\"b\":%u,\"k\":[",
                      i ? "," : "", p->id, p->name, p->limit_cs, p->open_cs, p->hr_min_cs, p->hr_max_cs);
        for (int j = 0; j < p->learn.n; j++)
            k += snprintf(b + k, bn - (size_t)k, "%s[%u,%u]", j ? "," : "", p->learn.bpm[j], p->learn.cs[j]);
        // Vitesses sur la droite, tous les 10 bpm (20 si la plage est large) : 8 au plus.
        k += snprintf(b + k, bn - (size_t)k, "],\"e\":[");
        if (p->learn.n) {
            int lo = p->learn.bpm[0] - HRL_REACH_BPM, hi = p->learn.bpm[p->learn.n - 1] + 30;
            int st = hi - lo >= 80 ? 20 : 10, cnt = 0;
            for (int x = (lo + st - 1) / st * st; x <= hi && x <= 225 && cnt < 8; x += st) {
                uint16_t v = hrl_lookup(&p->learn, (uint8_t)x);
                if (v) k += snprintf(b + k, bn - (size_t)k, "%s[%d,%u]", cnt++ ? "," : "", x, v);
            }
        }
        k += snprintf(b + k, bn - (size_t)k, "]}");
    }
    app_unlock();
    if (k > 0 && (size_t)k < bn - 3) k += snprintf(b + k, bn - (size_t)k, "]}");
    return k;
}
