#include "workout.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------- Analyse du texte ----------

static const char *skip_ws(const char *p)
{
    while (*p == ' ' || *p == '\t' || *p == '\r') p++;
    return p;
}

// Lit un token jusqu'à un espace / fin de ligne.
static const char *read_tok(const char *p, char *tok, int len)
{
    int i = 0;
    p = skip_ws(p);
    while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != ';' && *p != '\r') {
        if (i < len - 1) tok[i++] = *p;
        p++;
    }
    tok[i] = 0;
    return p;
}

// « 10.3 » ou « 10,3 » -> 1030 (centièmes). false si invalide.
static bool parse_cs(const char *t, uint16_t *out)
{
    if (!*t) return false;
    uint32_t ip = 0, fp = 0;
    int fd = 0;
    bool dot = false, any = false;
    for (const char *p = t; *p; p++) {
        if (isdigit((unsigned char)*p)) {
            any = true;
            if (!dot) {
                ip = ip * 10 + (uint32_t)(*p - '0');
                if (ip > 600) return false;
            } else if (fd < 2) {
                fp = fp * 10 + (uint32_t)(*p - '0');
                fd++;
            }
        } else if ((*p == '.' || *p == ',') && !dot) {
            dot = true;
        } else {
            return false;
        }
    }
    if (!any) return false;
    if (fd == 1) fp *= 10;
    *out = (uint16_t)(ip * 100 + fp);
    return true;
}

// « mm:ss », « h:mm:ss » ou secondes -> secondes.
static bool parse_dur(const char *t, uint32_t *out)
{
    uint32_t parts[3] = {0};
    int n = 0;
    bool digit = false;
    for (const char *p = t; *p; p++) {
        if (isdigit((unsigned char)*p)) {
            parts[n] = parts[n] * 10 + (uint32_t)(*p - '0');
            if (parts[n] > 100000) return false;
            digit = true;
        } else if (*p == ':' && digit && n < 2) {
            n++;
            digit = false;
        } else {
            return false;
        }
    }
    if (!digit) return false;
    uint32_t s;
    if (n == 0) s = parts[0];
    else if (n == 1) s = parts[0] * 60 + parts[1];
    else s = parts[0] * 3600 + parts[1] * 60 + parts[2];
    *out = s;
    return true;
}

uint16_t workout_pace_to_cs(uint32_t spk)
{
    if (spk == 0) return 0;
    return (uint16_t)((360000u + spk / 2) / spk);
}

static void set_err(char *err, int len, int line, const char *msg)
{
    if (err && len > 0) snprintf(err, (size_t)len, "ligne %d : %s", line, msg);
}

bool workout_parse(const char *text, workout_t *w, char *err, int err_len)
{
    memset(w, 0, sizeof(*w));
    if (err && err_len > 0) err[0] = 0;
    const char *p = text;
    int line = 1;
    while (*p) {
        p = skip_ws(p);
        if (*p == '\n') { line++; p++; continue; }
        if (*p == ';') { p++; continue; }
        if (!*p) break;
        if (*p == '#') {                       // commentaire
            while (*p && *p != '\n') p++;
            continue;
        }
        char tok[24];
        p = read_tok(p, tok, sizeof tok);
        wk_step_t st;
        memset(&st, 0, sizeof st);
        if (!parse_dur(tok, &st.dur_s) || st.dur_s == 0 || st.dur_s > 6 * 3600) {
            set_err(err, err_len, line, "duree invalide");
            return false;
        }
        p = read_tok(p, tok, sizeof tok);
        if (!strcmp(tok, "fc") || !strcmp(tok, "FC")) {
            char a[16], b[16], c[16], d[16];
            p = read_tok(p, a, sizeof a);
            p = read_tok(p, b, sizeof b);
            p = read_tok(p, c, sizeof c);
            p = read_tok(p, d, sizeof d);
            int bpm = atoi(a);
            st.kind = WK_HR;
            if (bpm < 60 || bpm > 210 || !parse_cs(b, &st.hr_start_cs) || !parse_cs(c, &st.hr_min_cs) ||
                !parse_cs(d, &st.hr_max_cs) || st.hr_min_cs > st.hr_max_cs ||
                st.hr_start_cs == 0 || st.hr_min_cs == 0 || st.hr_max_cs > 3000) {
                set_err(err, err_len, line, "attendu : fc <bpm> <depart> <min> <max>");
                return false;
            }
            st.hr_bpm = (uint8_t)bpm;
        } else if (strchr(tok, ':')) {
            uint32_t spk;
            if (!parse_dur(tok, &spk) || spk < 120 || spk > 3600) {
                set_err(err, err_len, line, "allure invalide");
                return false;
            }
            st.kind = WK_SPEED;
            st.speed_cs = workout_pace_to_cs(spk);
        } else {
            st.kind = WK_SPEED;
            if (!parse_cs(tok, &st.speed_cs) || st.speed_cs == 0 || st.speed_cs > 3000) {
                set_err(err, err_len, line, "vitesse invalide");
                return false;
            }
        }
        // reste de la ligne : doit être vide
        p = skip_ws(p);
        if (*p && *p != '\n' && *p != ';') {
            set_err(err, err_len, line, "texte en trop");
            return false;
        }
        if (w->n >= WK_MAX_STEPS) {
            set_err(err, err_len, line, "trop de paliers");
            return false;
        }
        w->steps[w->n++] = st;
    }
    if (w->n == 0) {
        set_err(err, err_len, 1, "seance vide");
        return false;
    }
    return true;
}

uint32_t workout_total_s(const workout_t *w)
{
    uint32_t t = 0;
    for (int i = 0; i < w->n; i++) t += w->steps[i].dur_s;
    return t;
}

// ---------- Déroulement ----------

void runner_init(runner_t *r) { memset(r, 0, sizeof(*r)); }

static void enter_step(runner_t *r, uint32_t now)
{
    const wk_step_t *st = &r->w.steps[r->idx];
    r->hr_reached = false;
    if (st->kind == WK_HR) {
        hrreg_params_t p = {st->hr_bpm, st->hr_start_cs, st->hr_min_cs, st->hr_max_cs, 0, 0};
        hrreg_start(&r->hr, &p, now);
    } else {
        hrreg_stop(&r->hr);
    }
}

// Vitesse de l'étape FC déjà atteinte et plus de FC récente : la bande ne monte plus (limite relevée pendant la
// coupure, par exemple).
static uint16_t no_hr_hold(runner_t *r, const safety_t *s, uint16_t v, uint32_t now)
{
    if (v == r->current_cs) r->hr_reached = true;
    if (r->hr_reached && v > r->current_cs && !hrreg_hr_fresh(&r->hr, now)) return safety_clamp_speed(s, r->current_cs);
    return v;
}

static uint16_t step_cs(runner_t *r, const safety_t *s, uint8_t i, uint32_t now, bool current)
{
    const wk_step_t *st = &r->w.steps[i];
    if (st->kind == WK_SPEED) return safety_clamp_speed(s, st->speed_cs);
    if (!current) {
        uint16_t v = st->hr_start_cs;   // même vitesse que hrreg_start : dans les bornes de la ligne
        if (v < st->hr_min_cs) v = st->hr_min_cs;
        if (v > st->hr_max_cs) v = st->hr_max_cs;
        return safety_clamp_speed(s, v);
    }
    hrreg_set_limit(&r->hr, safety_clamp_speed(s, safety_effective_max(s)));
    return no_hr_hold(r, s, safety_clamp_speed(s, hrreg_tick(&r->hr, now)), now);
}

void runner_begin(runner_t *r, const workout_t *w, uint32_t now)
{
    runner_init(r);
    r->w = *w;
    r->state = RS_STARTING;
    r->phase_start_ms = now;
    r->last_tick_ms = now;
    r->idx = 0;
    r->step_id = 1;
    enter_step(r, now);
}

void runner_suspend(runner_t *r, uint32_t now)
{
    r->start_warn_cs = 0;
    if (r->state == RS_RUNNING || r->state == RS_STARTING) {
        r->suspended_at_ms = now;
        r->state = RS_SUSPENDED;
    } else if (r->state == RS_RESUMING) {
        r->state = RS_SUSPENDED;      // garde le moment de la suspension d'origine
    }
}

void runner_resume(runner_t *r, uint32_t now)
{
    if (r->state != RS_SUSPENDED) return;
    r->state = RS_RESUMING;
    r->phase_start_ms = now;
}

void runner_abort(runner_t *r)
{
    hrreg_stop(&r->hr);
    r->state = RS_IDLE;
}

void runner_on_hr(runner_t *r, uint8_t bpm, uint32_t now)
{
    if (r->state == RS_RUNNING) hrreg_on_hr(&r->hr, bpm, now);
}

void runner_set_capped(runner_t *r, uint16_t cs)
{
    if (r->state != RS_RUNNING || cs >= r->current_cs) return;
    r->current_cs = cs;
    r->pacer.last_sent_cs = cs;
}

bool runner_active(const runner_t *r)
{
    return r->state != RS_IDLE && r->state != RS_DONE;
}

uint32_t runner_elapsed_total_s(const runner_t *r)
{
    uint32_t t = 0;
    for (int i = 0; i < r->idx && i < r->w.n; i++) t += r->w.steps[i].dur_s;
    return t + r->step_elapsed_ms / 1000;
}

void runner_tick(runner_t *r, const safety_t *s, uint32_t now, runner_out_t *out)
{
    memset(out, 0, sizeof(*out));
    uint32_t dt = now - r->last_tick_ms;
    r->last_tick_ms = now;

    switch (r->state) {
    case RS_STARTING:
    case RS_RESUMING: {
        uint16_t target = step_cs(r, s, r->idx, now, false);
        if (r->w.steps[r->idx].kind == WK_HR && r->hr.active) target = safety_clamp_speed(s, r->hr.speed_cs);
        if (r->hr_reached && target > r->current_cs && !hrreg_hr_fresh(&r->hr, now))
            target = safety_clamp_speed(s, r->current_cs);
        // Vitesse annoncée relevée pendant l'alerte (limite relevée) : 5 s complètes à nouveau.
        if (r->start_warn_cs && safety_requires_warning(r->start_warn_cs, target)) r->phase_start_ms = now;
        if (!r->start_warn_cs || target < r->start_warn_cs || r->phase_start_ms == now) r->start_warn_cs = target;
        uint32_t el = now - r->phase_start_ms;
        if (el >= SAFETY_WARN_MS) {
            if (r->hr.active)
                hrreg_shift(&r->hr, now - (r->state == RS_RESUMING ? r->suspended_at_ms : r->hr.start_ms));
            r->start_warn_cs = 0;
            r->state = RS_RUNNING;
            out->cmd_start = true;
            out->cmd_speed = true;
            out->speed_cs = target;
            r->current_cs = target;
            pacer_reset(&r->pacer, target);
        } else {
            out->warning = true;
            out->warning_left_ms = SAFETY_WARN_MS - el;
            out->warning_cs = target;
        }
        return;
    }
    case RS_RUNNING:
        break;
    default:
        return;
    }

    r->step_elapsed_ms += dt;
    while (r->step_elapsed_ms >= r->w.steps[r->idx].dur_s * 1000u) {
        r->step_elapsed_ms -= r->w.steps[r->idx].dur_s * 1000u;
        r->idx++;
        r->step_id++;
        if (r->idx >= r->w.n) {
            r->idx = (uint8_t)(r->w.n - 1);
            r->step_elapsed_ms = r->w.steps[r->idx].dur_s * 1000u;
            r->state = RS_DONE;
            hrreg_stop(&r->hr);
            out->cmd_stop = true;
            return;
        }
        enter_step(r, now);
    }

    pacer_in_t in;
    memset(&in, 0, sizeof in);
    in.step_id = r->step_id;
    in.max_cs = safety_clamp_speed(s, safety_effective_max(s));
    in.desired_cs = step_cs(r, s, r->idx, now, true);
    if (r->idx + 1 < r->w.n) {
        in.next_valid = true;
        in.next_cs = step_cs(r, s, (uint8_t)(r->idx + 1), now, false);
    }
    in.remaining_known = true;
    in.step_total_ms = r->w.steps[r->idx].dur_s * 1000u;
    in.remaining_ms = in.step_total_ms - r->step_elapsed_ms;

    pacer_out_t po;
    pacer_tick(&r->pacer, &in, now, &po);
    if (po.send) {
        out->cmd_speed = true;
        out->speed_cs = po.send_cs;
        r->current_cs = po.send_cs;
    }
    out->warning = po.warning;
    out->warning_left_ms = po.warning_left_ms;
    out->warning_cs = po.warning_cs;
}

const char *runner_state_name(runner_state_t st)
{
    switch (st) {
    case RS_IDLE: return "aucune";
    case RS_STARTING: return "depart";
    case RS_RUNNING: return "en cours";
    case RS_SUSPENDED: return "suspendue";
    case RS_RESUMING: return "reprise";
    case RS_DONE: return "terminee";
    default: return "?";
    }
}
