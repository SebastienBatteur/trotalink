#include "remote.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "control.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "link.h"
#include "uartlink.h"

#define STATE_EVERY_MS 500

// ---------- état ----------

static void json_str(char *out, size_t n, const char *s)
{
    size_t k = 0;
    for (; *s && k + 2 < n; s++) {
        if (*s == '"' || *s == '\\') out[k++] = '\\';
        out[k++] = (*s >= 0x20) ? *s : ' ';
    }
    out[k] = 0;
}

static const char *mode_name(app_mode_t m)
{
    switch (m) {
    case MODE_MANUAL: return "manuel";
    case MODE_WORKOUT: return "seance";
    case MODE_WATCH: return "montre";
    default: return "aucun";
    }
}

// État pour la page (le relais y ajoute réseau, code d'accès, journal et mises à jour).
static int state_json(char *b, size_t bn)
{
    char fwver[40];
    json_str(fwver, sizeof fwver, esp_app_get_description()->version);
    uint32_t now = app_now_ms();
    app_lock();
    app_t *a = &g_app;
    const runner_t *rn = &a->runner;
    const watchfollow_t *w = &a->wf;
    uint32_t total = workout_total_s(&rn->w);
    uint32_t step_left = 0;
    if (rn->w.n) step_left = rn->w.steps[rn->idx].dur_s - rn->step_elapsed_ms / 1000;
    uint16_t belt = fp_speed_cs(&a->fp);
    bool hr_fresh = (now - a->hr_last_ms) < 5000;
    // Profil actif : nom (sans guillemets ni barres obliques, prof_set_name) et limite personnelle.
    const profile_t *pact = a->prof_active >= 0 && a->prof_active < a->profiles.n ? &a->profiles.p[a->prof_active] : NULL;
    int n = snprintf(b, bn,
        "{\"t\":%lu,\"fw\":\"%s\","
        "\"tm\":{\"conn\":%d,\"ready\":%d,\"speed\":%u,\"belt\":%u,\"dist\":%lu,\"incl\":%d,\"max\":%u,\"rmax\":%u,\"rej\":%lu,\"rssi\":%d,\"rsmin\":%d},"
        "\"watch\":{\"conn\":%d,\"enc\":%d},"
        "\"hr\":{\"bpm\":%u,\"fresh\":%d,\"sub\":%d},\"cad\":%u,"
        "\"relay\":{\"present\":%d,\"ver\":%u,\"ble\":%u,\"rx\":%u,\"steps\":%lu,\"age\":%lu},"
        "\"mode\":\"%s\",\"susp\":%d,\"reason\":\"%s\",\"cmd\":%u,"
        "\"warn\":{\"on\":%d,\"left\":%lu,\"cs\":%u},"
        "\"run\":{\"state\":\"%s\",\"idx\":%u,\"n\":%u,\"el\":%lu,\"total\":%lu,\"left\":%lu,\"kind\":%d,\"hrt\":%u,\"hravg\":%u},"
        "\"wf\":{\"state\":\"%s\",\"lost\":%d,\"have\":%d,\"active\":%d,\"timer\":%u,\"idx\":%u,\"type\":%u,\"lo\":%u,"
        "\"hi\":%u,\"dt\":%u,\"dur\":%u,\"nv\":%d,\"ntype\":%u,\"nlo\":%u,\"nhi\":%u,\"hrt\":%u,\"notm\":%d},"
        "\"set\":{\"limit\":%u,\"wstart\":%d,\"open\":%u,\"hrmin\":%u,\"hrmax\":%u,\"learn\":%d},\"prof\":{\"rev\":%u,\"act\":%d,\"pn\":\"%s\",\"plim\":%u,\"fgn\":%d,\"lrn\":%u,\"lcs\":%u},\"ota\":%d,"
        "\"crs\":{\"ld\":%d,\"on\":%d,\"susp\":%d,\"done\":%d,\"n\":%u,\"step\":%u,\"pos\":%ld,\"tgt\":%d,"
        "\"sent\":%d,\"ok\":%d,\"rk\":%d,\"rmin\":%d,\"rmax\":%d,\"scale\":%u,\"max\":%d,\"start\":%lu},"
        "\"essai\":{\"st\":\"%s\",\"end\":\"%s\",\"why\":\"%s\",\"step\":%d,\"p\":%d,\"k\":%d,\"att\":%d,\"left\":%lu,"
        "\"wcs\":%u,\"rev\":%u}}",
        (unsigned long)(now / 1000), fwver,
        a->tm_connected, a->tm_ready, a->tm_speed_cs, belt, (unsigned long)(fp_distance_dm(&a->fp) / 10),
        a->tm_incline_dp, safety_effective_max(&a->safety), a->range_known ? a->range.max_cs : 0,
        (unsigned long)a->tm_rejected, a->tm_rssi, a->tm_rssi_min,
        a->watch_connected, a->watch_encrypted,
        a->hr_bpm, hr_fresh, a->hr_subscribed, fp_cadence_spm(belt),
        a->relay_present, a->relay_version, a->relay_ble, a->relay_rx, (unsigned long)a->step_msgs,
        (unsigned long)(a->step_msgs ? (now - a->step_last_ms) / 1000 : 0),
        mode_name(a->mode), a->safety.suspended, safety_reason_name(a->safety.reason), a->last_cmd_cs,
        a->warning, (unsigned long)a->warning_left_ms, a->warning_cs,
        runner_state_name(rn->state), rn->idx + 1, rn->w.n, (unsigned long)runner_elapsed_total_s(rn),
        (unsigned long)total, (unsigned long)step_left, rn->w.n ? (int)rn->w.steps[rn->idx].kind : 0,
        rn->hr.active ? rn->hr.p.target_bpm : 0, rn->hr.last_avg,
        wf_state_name(w->state), w->lost, w->have_msg, w->msg.workout_active, w->msg.timer, w->msg.index,
        w->msg.cur.type, w->msg.cur.lo, w->msg.cur.hi, w->msg.cur.dur_type, w->msg.cur.dur, w->msg.next_valid,
        w->msg.next.type, w->msg.next.lo, w->msg.next.hi, w->hr.active ? w->hr.p.target_bpm : 0, w->no_tm,
        a->settings.user_limit_cs, a->settings.watch_start, a->settings.open_cs, a->settings.hr_min_cs,
        a->settings.hr_max_cs, a->settings.learn, a->prof_rev, a->prof_active, pact ? pact->name : "", pact ? pact->limit_cs : 0, a->w_foreign,
        a->mode == MODE_WATCH && a->wf.hr_step ? a->wf.lrn_bpm : 0, a->mode == MODE_WATCH && a->wf.hr_step ? a->wf.lrn_cs : 0, a->ota_busy,
        a->course.loaded, a->course.par.enabled, a->course.suspended, a->course.done, a->course.p.n, a->course.p.step_m,
        (long)a->course.pos_m, a->course.want_dp, a->course.sent_valid ? a->course.sent_dp : -9999, a->incline_ok,
        a->irange_known, a->irange.min_dp, a->irange.max_dp, a->course.par.scale_pc, a->course.par.max_dp,
        (unsigned long)a->course.par.start_m,
        es_state_name(a->essai.state), es_end_name(a->essai.end), es_reason_name(a->essai.reason),
        (int)a->essai.step + 1, (int)a->essai.prompt, (int)es_prompt_kind(a->essai.prompt), a->essai.att,
        (unsigned long)es_left_ms(&a->essai, now), a->essai.warn_cs, a->essai.rev);
    app_unlock();
    return n;
}

// Résultats de l'essai du matériel, pour la page de l'assistant (le relais les garde et les sert
// par /api/essai). Jamais : adresse Bluetooth, numéro de série, sel.
static int essai_json(char *b, size_t bn)
{
    app_lock();
    const essai_t *e = &g_app.essai;
    const es_in_t *i = &e->info;
    char dis[4][56];
    for (int k = 0; k < 4; k++) json_str(dis[k], sizeof dis[k], g_app.dis[k]);
    // Montre : identifiant salé (source : 1 champ, 2 adresse), numéro de pièce et firmware du champ.
    char wpart[13] = "", wfw[8] = "";
    if (g_app.w_ident_ok) {
        ws_ident_part(&g_app.w_ident, wpart);
        ws_ident_fw(&g_app.w_ident, wfw);
    }
    int n = snprintf(b, bn,
                     "{\"rev\":%u,\"st\":\"%s\",\"end\":\"%s\",\"why\":\"%s\",\"c\":%u,\"id\":\"%s\","
                     "\"dis\":[\"%s\",\"%s\",\"%s\",\"%s\"],\"fk\":%d,\"feat\":\"0x%08lX\",\"cib\":\"0x%08lX\","
                     "\"vk\":%d,\"v\":[%u,%u,%u],\"ik\":%d,\"i\":[%d,%d,%u],\"hi\":%u,\"lo\":%u,\"inc\":%d,"
                     "\"w\":{\"id\":\"%s\",\"src\":%u,\"piece\":\"%s\",\"fw\":\"%s\"},\"res\":[",
                     e->rev, es_state_name(e->state), es_end_name(e->end), es_reason_name(e->reason), e->courses,
                     g_app.tm_id, dis[0], dis[1], dis[2], dis[3], i->feat_known, (unsigned long)i->feat_machine,
                     (unsigned long)i->feat_target, i->range_known, i->vmin_cs, i->vmax_cs, i->vstep_cs,
                     i->irange_known, i->imin_dp, i->imax_dp, i->istep_dp, e->hi_cs, e->lo_cs, e->incl_dp, g_app.w_id,
                     g_app.w_id_src, wpart, wfw);
    bool first = true;
    for (int t = 0; t < ES_NT && n > 0 && (size_t)n < bn - 80; t++) {
        const es_res_t *r = &e->res[t];
        if (!r->st) continue;
        char lu[2 * ES_LU_LEN];
        json_str(lu, sizeof lu, r->lu);
        n += snprintf(b + n, bn - (size_t)n, "%s[\"%s\",\"%s\",\"%s\",%u,%ld,%ld,%d,\"%s\"]", first ? "" : ",",
                      es_test_name((es_test_t)t), es_status_name((es_status_t)r->st),
                      es_source_name((es_source_t)r->src), r->why, (long)r->v1, (long)r->v2, r->att, lu);
        first = false;
    }
    app_unlock();
    if (n > 0 && (size_t)n < bn - 3) n += snprintf(b + n, bn - (size_t)n, "]}");
    return n;
}

void remote_tick(uint32_t now)
{
    static uint32_t last;
    static char b[2048];
    if (now - last < STATE_EVERY_MS || uartlink_ota_sending() || uartlink_ota_receiving()) return;
    last = now;
    int n = state_json(b, sizeof b);
    if (n > 0 && n < (int)sizeof b) uartlink_send_msg(MSG_STATE, 0, b, (size_t)n);
    else if (n >= (int)sizeof b) ESP_LOGW("remote", "etat trop long (%d octets)", n);
    // Résultats de l'essai : à chaque changement, et toutes les 10 s s'il y en a (relais redémarré).
    static uint16_t sent_rev;
    static uint32_t sent_ms;
    app_lock();
    uint16_t rev = g_app.essai.rev;
    bool have = g_app.essai.state != ES_IDLE;
    app_unlock();
    // Profils par montre : à chaque changement, et toutes les 10 s (relais redémarré).
    static uint16_t prof_sent_rev;
    static uint32_t prof_sent_ms;
    static bool prof_sent;
    app_lock();
    uint16_t prev = g_app.prof_rev;
    app_unlock();
    if (!prof_sent || prev != prof_sent_rev || now - prof_sent_ms >= 10000) {
        static char pb[1400];   // 4 profils de ~250 octets et l'en-tête
        uint16_t r;
        int k = control_profiles_json(pb, sizeof pb, &r);
        if (k > 0 && k < (int)sizeof pb) {
            uartlink_send_msg(MSG_PROF, 0, pb, (size_t)k);
            prof_sent = true;
            prof_sent_rev = r;
            prof_sent_ms = now;
        }
    }
    if (have && (rev != sent_rev || now - sent_ms >= 10000)) {
        static char eb[3000];   // 32 résultats au plus (≈ 60 octets chacun) et l'en-tête
        int k = essai_json(eb, sizeof eb);
        if (k > 0 && k < (int)sizeof eb) {
            uartlink_send_msg(MSG_ESSAI, 0, eb, (size_t)k);
            sent_rev = rev;
            sent_ms = now;
        }
    }
}

// ---------- journal et historique (appelés par control.c) ----------

void remote_event(const char *text)
{
    if (uartlink_ota_receiving()) return;
    uartlink_send_msg(MSG_EVENT, 0, text, strlen(text));
}

void history_reset(void) { uartlink_send_msg(MSG_HIST_RESET, 0, NULL, 0); }

void history_add(const hist_point_t *p)
{
    uint8_t b[11] = {(uint8_t)p->t_s, (uint8_t)(p->t_s >> 8), (uint8_t)(p->t_s >> 16), (uint8_t)(p->t_s >> 24),
                    (uint8_t)p->belt_cs, (uint8_t)(p->belt_cs >> 8), (uint8_t)p->target_cs,
                    (uint8_t)(p->target_cs >> 8), p->hr, p->hr_lo, p->hr_hi};
    uartlink_send_msg(MSG_HIST, 0, b, sizeof b);
}

// ---------- actions de la page (MSG_CALL), le relais a déjà vérifié le code d'accès ----------

// Valeur d'un champ « a=1&b=2 » (nombres seulement).
static uint16_t kv_u16(const char *body, const char *key, uint16_t def)
{
    size_t kl = strlen(key);
    for (const char *p = body; p && *p;) {
        if (!strncmp(p, key, kl) && p[kl] == '=') return (uint16_t)strtoul(p + kl + 1, NULL, 10);
        p = strchr(p, '&');
        if (p) p++;
    }
    return def;
}

static void result(uint8_t id, bool ok, const char *msg)
{
    char b[200], esc[160];
    json_str(esc, sizeof esc, msg ? msg : "");
    int n = snprintf(b, sizeof b, "{\"ok\":%s,\"msg\":\"%s\"}", ok ? "true" : "false", esc);
    uartlink_send_msg(MSG_RESULT, id, b, (size_t)n);
}

static void call(uint8_t id, const char *path, const char *body)
{
    // Mise à jour en cours : seul le STOP agit encore.
    if (control_updating() && strcmp(path, "/api/stop") && strcmp(path, "/api/can_update") &&
        strcmp(path, "/api/update_begin")) {
        result(id, false, "mise a jour en cours");
        return;
    }
    bool moves = !strcmp(path, "/api/session") || !strcmp(path, "/api/resume") || !strcmp(path, "/api/follow") ||
                 !strcmp(path, "/api/course") || !strcmp(path, "/api/course_set");
    if ((moves || (!strcmp(path, "/api/essai") && !strncmp(body, "start", 5))) && uartlink_ota_receiving()) {
        result(id, false, "mise a jour en cours");
        return;
    }
    if (!strcmp(path, "/api/stop")) {
        control_stop("page web");
        result(id, true, "STOP");
    } else if (!strcmp(path, "/api/session")) {
        char err[80] = "";
        bool ok = control_start_workout(body, err, sizeof err);
        result(id, ok, ok ? "seance lancee" : err);
    } else if (!strcmp(path, "/api/resume")) {
        bool ok = control_resume();
        result(id, ok, ok ? "reprise" : "tapis non connecte");
    } else if (!strcmp(path, "/api/follow")) {
        bool on = body[0] != '0';
        bool ok = control_follow(on);
        result(id, ok, !ok ? "essai du materiel en cours" : on ? "suivi arme" : "suivi desarme");
    } else if (!strcmp(path, "/api/profile")) {
        char m[80];
        bool ok = control_profile(body, m, sizeof m);
        result(id, ok, m);
    } else if (!strcmp(path, "/api/essai")) {
        char m[80];
        bool ok = control_essai(body, m, sizeof m);
        result(id, ok, m);
    } else if (!strcmp(path, "/api/settings")) {
        app_lock();
        settings_t s = g_app.settings;
        app_unlock();
        s.user_limit_cs = kv_u16(body, "limit", s.user_limit_cs);
        s.watch_start = kv_u16(body, "wstart", s.watch_start) != 0;
    s.learn = kv_u16(body, "learn", s.learn) != 0;
        s.open_cs = kv_u16(body, "open", s.open_cs);
        s.hr_min_cs = kv_u16(body, "hrmin", s.hr_min_cs);
        s.hr_max_cs = kv_u16(body, "hrmax", s.hr_max_cs);
        if (s.user_limit_cs < 100 || s.user_limit_cs > 2500 || s.open_cs < 100 || s.open_cs > 2000 ||
            s.hr_min_cs < 100 || s.hr_max_cs > 2500 || s.hr_min_cs > s.hr_max_cs) {
            result(id, false, "valeurs hors limites");
            return;
        }
        control_set_settings(&s);
        result(id, true, "reglages enregistres");
    } else if (!strcmp(path, "/api/course")) {
        char err[60] = "";
        bool ok = control_course_load(body, err, sizeof err);
        result(id, ok, ok ? (body[0] ? "parcours charge" : "parcours retire") : err);
    } else if (!strcmp(path, "/api/course_set")) {
        app_lock();
        crs_params_t p = g_app.course.par;
        app_unlock();
        p.enabled = kv_u16(body, "on", p.enabled) != 0;
        uint16_t sc = kv_u16(body, "scale", p.scale_pc);
        uint16_t mx = kv_u16(body, "max", (uint16_t)p.max_dp);
        uint16_t st = kv_u16(body, "start", 0xFFFF);   // en dizaines de mètres
        uint16_t pos = kv_u16(body, "pos", 0xFFFF);    // idem, « recaler maintenant »
        if (sc > 200 || mx > 400) {
            result(id, false, "valeurs hors limites");
            return;
        }
        p.scale_pc = (uint8_t)sc;
        p.max_dp = (int16_t)mx;
        if (st != 0xFFFF) p.start_m = (uint32_t)st * 10u;
        control_course_params(&p, pos != 0xFFFF, (uint32_t)pos * 10u);
        result(id, true, "reglages du parcours enregistres");
    } else if (!strcmp(path, "/api/can_update")) {
        char why[48] = "";
        bool ok = control_can_update(why, sizeof why);
        result(id, ok, ok ? "possible" : why);
    } else if (!strcmp(path, "/api/update_begin")) {
        char why[48] = "";
        bool ok = control_update_begin(why, sizeof why);
        result(id, ok, ok ? "possible" : why);
    } else if (!strcmp(path, "/api/factory")) {
        // Remise à zéro complète demandée par la page : le relais s'efface après notre accord.
        char why[64] = "";
        bool ok = control_factory_reset("page web", why, sizeof why);
        result(id, ok, why);
    } else {
        result(id, false, "action inconnue");
    }
}

// ---------- commandes de console pour le relais ----------

static SemaphoreHandle_t s_cmd_done;
static uint8_t s_cmd_id;
static char *s_cmd_out;
static size_t s_cmd_n;

bool remote_relay_cmd(const char *cmd, char *out, size_t n)
{
    if (!s_cmd_done) s_cmd_done = xSemaphoreCreateBinary();
    xSemaphoreTake(s_cmd_done, 0);
    s_cmd_out = out;
    s_cmd_n = n;
    s_cmd_id++;
    uartlink_send_msg(MSG_CMD, s_cmd_id, cmd, strlen(cmd));
    bool ok = xSemaphoreTake(s_cmd_done, pdMS_TO_TICKS(3000)) == pdTRUE;
    s_cmd_out = NULL;
    return ok;
}

void remote_on_msg(uint8_t kind, uint8_t id, const uint8_t *d, size_t n)
{
    if (kind == MSG_CALL) {
        const char *path = (const char *)d;
        size_t pl = strnlen(path, n);
        const char *body = pl < n ? path + pl + 1 : "";
        call(id, path, body);
    } else if (kind == MSG_CMD_RESULT && s_cmd_out && id == s_cmd_id) {
        snprintf(s_cmd_out, s_cmd_n, "%s", (const char *)d);
        xSemaphoreGive(s_cmd_done);
    }
}
