#include "control.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "ble.h"
#include "remote.h"
#include "driver/gpio.h"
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

#define LOG_N 40
static struct {
    uint32_t t_ms;
    char text[88];
} s_log[LOG_N];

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

static wf_settings_t wf_cfg(void)
{
    wf_settings_t c = {g_app.settings.open_cs, g_app.settings.hr_min_cs, g_app.settings.hr_max_cs,
                       g_app.settings.watch_start};
    return c;
}

void control_init(void)
{
    s_lock = xSemaphoreCreateRecursiveMutex();
    memset(&g_app, 0, sizeof g_app);
    settings_load(&g_app.settings);
    course_store_load(&g_app.course);
    safety_init(&g_app.safety, g_app.settings.user_limit_cs);
    fp_init(&g_app.fp);
    runner_init(&g_app.runner);
    wf_settings_t c = wf_cfg();
    wf_init(&g_app.wf, &c);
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
    uint8_t d[6 + 32], salt[16];
    size_t n = 6, sl = strlen(g_app.dis[DIS_SERIAL]);
    memcpy(d, g_app.tm_addr, 6);
    memcpy(d + 6, g_app.dis[DIS_SERIAL], sl);
    n += sl;
    ident_salt(salt);
    es_machine_id(salt, d, n, 't', g_app.tm_id);
    memset(salt, 0, sizeof salt);
}

// ---------- événements ----------

void control_on_tm_link(bool up)
{
    uint32_t now = app_now_ms();
    app_lock();
    bool was_up = g_app.tm_connected;
    g_app.tm_connected = up;
    g_app.tm_ready = false;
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

void control_on_watch_ident(const ws_ident_t *m)
{
    app_lock();
    bool same = g_app.w_ident_ok && !memcmp(&g_app.w_ident, m, sizeof *m);
    g_app.w_ident = *m;
    g_app.w_ident_ok = true;
    watch_make_id();
    app_unlock();
    if (!same) {
        char p[13], fw[8];
        ws_ident_part(m, p);
        ws_ident_fw(m, fw);
        app_event("Montre identifiee par le champ : %s, firmware %s", p[0] ? p : "piece inconnue", fw[0] ? fw : "inconnu");
    }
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
    uint32_t now = app_now_ms();
    app_lock();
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

void control_on_tm_data(const ftms_treadmill_data_t *d)
{
    uint32_t now = app_now_ms();
    app_lock();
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
        fp_on_treadmill_speed(&g_app.fp, now, d->speed_cs);
    }
    if (d->has_distance) g_app.tm_distance_m = d->distance_m;
    if (d->has_incline) g_app.tm_incline_dp = d->incline_dp;
    if (d->has_hr && d->hr_bpm && g_app.mode == MODE_ESSAI) es_on_tm_hr(&g_app.essai, d->hr_bpm);
    app_unlock();
}

void control_on_tm_status(const ftms_status_t *s)
{
    uint32_t now = app_now_ms();
    app_lock();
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
    } else if (ev != SEV_IGNORED) {
        app_event("STATUS %s%s", ftms_status_name(s->op),
                  g_app.safety.suspended ? " : commande suspendue" : "");
        if (g_app.mode == MODE_WORKOUT && ev != SEV_CONSOLE_START) runner_suspend(&g_app.runner, now);
        if (g_app.mode == MODE_WATCH) {
            wf_on_console(&g_app.wf, ev, g_app.tm_speed_cs, now);
            if (ev == SEV_CONSOLE_START && g_app.wf.state == WF_RUNNING) {
                safety_resume(&g_app.safety);   // démarrage console = action explicite
                app_event("Demarrage console : suivi de la montre repris");
            }
        }
    }
    app_unlock();
}

void control_on_hr(uint8_t bpm)
{
    uint32_t now = app_now_ms();
    app_lock();
    g_app.hr_bpm = bpm;
    if (hrreg_valid_bpm(bpm)) {
        g_app.hr_last_ms = now;
        runner_on_hr(&g_app.runner, bpm, now);
        wf_on_hr(&g_app.wf, bpm, now);
    }
    app_unlock();
}

void control_on_step(const ws_msg_t *m)
{
    uint32_t now = app_now_ms();
    app_lock();
    g_app.step_msgs++;
    g_app.step_last_ms = now;
    wf_out_t o;
    wf_state_t before = g_app.wf.state;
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
        if (before != g_app.wf.state) app_event("Montre : %s", wf_state_name(g_app.wf.state));
    }
    app_unlock();
}

// ---------- commandes utilisateur ----------

void control_stop(const char *source)
{
    app_lock();
    s_pending.stop = true;
    s_pending.start = s_pending.speed = s_pending.pause = false;
    safety_suspend(&g_app.safety, SUSP_USER_STOP);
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
    bool ok = g_app.tm_ready && !g_app.ota_busy && !essai && !wf_controls_belt(&g_app.wf) &&
              (!runner_active(&g_app.runner) || g_app.runner.state == RS_SUSPENDED);
    if (!ok) {
        snprintf(err, (size_t)err_len, "%s", !g_app.tm_ready ? "tapis non connecte" : g_app.ota_busy ? "mise a jour en cours" :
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

void control_resume(void)
{
    uint32_t now = app_now_ms();
    app_lock();
    if (g_app.mode == MODE_ESSAI) {   // l'essai a sa propre reprise (« Continuer »)
        app_unlock();
        return;
    }
    if (g_app.mode == MODE_WORKOUT) runner_resume(&g_app.runner, now);
    else if (g_app.mode == MODE_WATCH) wf_resume_user(&g_app.wf, now);
    crs_resume(&g_app.course);
    app_unlock();
    tm_cmd_request_control();
    app_event("Reprise demandee");
}

bool control_follow(bool on)
{
    app_lock();
    if (es_active(&g_app.essai)) {
        app_unlock();
        app_event("Refuse : essai du materiel en cours");
        return false;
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

// Valeur d'un champ « a=1&b=x » (encodé comme un formulaire), décodée.
static bool kv_get(const char *body, const char *key, char *out, size_t n)
{
    size_t kl = strlen(key);
    for (const char *p = body; p && *p;) {
        if (!strncmp(p, key, kl) && p[kl] == '=') {
            size_t k = 0;
            for (p += kl + 1; *p && *p != '&' && k + 1 < n; p++) {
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
        p = strchr(p, '&');
        if (p) p++;
    }
    return false;
}

static bool kv_on(const char *body, const char *key)
{
    char v[4] = "";
    return kv_get(body, key, v, sizeof v) && v[0] == '1';
}

bool control_essai(const char *body, char *msg, int msg_len)
{
    uint32_t now = app_now_ms();
    char act[12] = "";
    size_t al = strcspn(body, "&");
    if (al >= sizeof act) al = sizeof act - 1;
    memcpy(act, body, al);
    bool ok = true;
    const char *m = "";
    uint8_t courses = 0;
    app_lock();
    essai_t *e = &g_app.essai;
    if (es_active(e)) es_on_page(e, now);   // toute action de la page est un signe de vie
    if (!strcmp(act, "start")) {
        es_start_ctx_t c = {
            kv_on(body, "key"), kv_on(body, "nobody"), kv_on(body, "stop"), kv_on(body, "apps"),
            g_app.tm_ready, g_app.tm_speed_cs > 0 && now - g_app.tm_last_data_ms < 3000,
            runner_active(&g_app.runner), wf_controls_belt(&g_app.wf), g_app.ota_busy,
        };
        char p[12] = "tapis";
        kv_get(body, "parcours", p, sizeof p);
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
        kv_get(body, "p", p, sizeof p);
        kv_get(body, "c", c, sizeof c);
        kv_get(body, "lu", lu, sizeof lu);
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
        if (was && g_app.tm_speed_cs > 0) s_pending.stop = true;   // abandon bande en marche : arrêt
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
        g_app.mode = MODE_MANUAL;
        safety_resume(&g_app.safety);
    }
    app_unlock();
    tm_cmd_request_control();
    app_event("Commande manuelle armee");
}

void control_manual_start(void)
{
    app_lock();
    bool ok = g_app.mode == MODE_MANUAL && !g_app.safety.suspended;
    app_unlock();
    if (ok) tm_cmd_start();
    else app_event("Refuse : taper « armer » d'abord");
}

void control_manual_speed(uint16_t cs)
{
    app_lock();
    bool ok = g_app.mode == MODE_MANUAL && !g_app.safety.suspended;
    uint16_t v = safety_clamp_speed(&g_app.safety, cs);
    app_unlock();
    if (!ok) {
        app_event("Refuse : commande suspendue (%s)", safety_reason_name(g_app.safety.reason));
        return;
    }
    if (v != cs) app_event("Consigne ramenee a %u.%02u km/h", v / 100, v % 100);
    tm_cmd_speed(v);
}

void control_set_settings(const void *p)
{
    const settings_t *s = p;
    app_lock();
    g_app.settings = *s;
    safety_set_user_limit(&g_app.safety, s->user_limit_cs);
    wf_settings_t c = wf_cfg();
    wf_set_settings(&g_app.wf, &c);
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

bool control_factory_reset(const char *source, char *why, int len)
{
    static bool started;
    if (started) {
        snprintf(why, (size_t)len, "remise a zero deja en cours");
        return true;
    }
    app_lock();
    bool ota = g_app.ota_busy;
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
        uint32_t now = app_now_ms();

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

        app_lock();
        fp_tick(&g_app.fp, now);
        g_app.warning = false;

        if (g_app.mode == MODE_WORKOUT) {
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
            wf_tick(&g_app.wf, &g_app.safety, (float)fp_distance_dm(&g_app.fp) / 10.0f, fp_speed_cs(&g_app.fp), now, &o);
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
            if (before == WF_ARMED && g_app.wf.state == WF_STARTING) {
                history_reset();
                fp_reset_distance(&g_app.fp);
        crs_on_distance_reset(&g_app.course);
            }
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

        // Actions venues d'autres tâches (fin d'entraînement, pause montre).
        stop |= s_pending.stop;
        pause |= s_pending.pause;
        memset(&s_pending, 0, sizeof s_pending);

        if (start) safety_resume(&g_app.safety);   // départ/reprise après alerte = action explicite
        if (g_app.safety.suspended && !start) speed = false;   // jamais de consigne en suspension
        if (stop) {
            start = false;
            speed = false;
        }
        if (start && !g_app.tm_ready) {
            start = speed = false;
            safety_suspend(&g_app.safety, SUSP_LINK_LOST);
            if (g_app.mode == MODE_WORKOUT) runner_suspend(&g_app.runner, now);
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
                              (now - g_app.hr_last_ms) < 5000 ? g_app.hr_bpm : 0};
            history_add(&p);
        }
        app_unlock();

        if (es_ctrl) tm_cmd_request_control();
        apply(start, stop, pause, speed, cs, co.cmd, co.incline_dp);
        if (es_incl && !stop && !pause) tm_cmd_incline(es_incl_dp);
        if (es_disc) tm_force_disconnect();
        tm_pump(now);
        hr_tick(now);
        if (do_fp) fp_notify(fp_speed, fp_cad, fp_dist);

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
