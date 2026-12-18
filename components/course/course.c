#include "course.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void crs_default_params(crs_params_t *par)
{
    par->scale_pc = 100;
    par->max_dp = CRS_DEF_MAX_DP;
    par->start_m = 0;
    par->enabled = true;
}

void crs_init(course_t *c, const crs_params_t *par)
{
    memset(c, 0, sizeof *c);
    if (par) c->par = *par;
    else crs_default_params(&c->par);
}

static int hexv(char ch)
{
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

// Valeur du champ « key » (début de texte ou après '&'), longueur jusqu'au '&' suivant.
static const char *field(const char *body, const char *key, size_t *len)
{
    size_t kl = strlen(key);
    for (const char *p = body; p && *p;) {
        if (!strncmp(p, key, kl) && p[kl] == '=') {
            const char *v = p + kl + 1;
            const char *e = strchr(v, '&');
            *len = e ? (size_t)(e - v) : strlen(v);
            return v;
        }
        p = strchr(p, '&');
        if (p) p++;
    }
    return NULL;
}

bool crs_parse(const char *body, crs_profile_t *p, char *err, size_t err_len)
{
    size_t sl = 0, gl = 0;
    const char *s = body ? field(body, "step", &sl) : NULL;
    const char *g = body ? field(body, "g", &gl) : NULL;
    if (!s || !g) {
        snprintf(err, err_len, "parcours incomplet");
        return false;
    }
    long step = strtol(s, NULL, 10);
    if (step < 5 || step > 1000) {
        snprintf(err, err_len, "pas du profil invalide");
        return false;
    }
    if (gl == 0 || gl % 2 || gl / 2 > CRS_MAX_PTS) {
        snprintf(err, err_len, "profil : 1 a %d points", CRS_MAX_PTS);
        return false;
    }
    for (size_t i = 0; i < gl / 2; i++) {
        int hi = hexv(g[2 * i]), lo = hexv(g[2 * i + 1]);
        if (hi < 0 || lo < 0) {
            snprintf(err, err_len, "profil illisible");
            return false;
        }
        p->g[i] = (int8_t)(uint8_t)(hi * 16 + lo);
    }
    p->step_m = (uint16_t)step;
    p->n = (uint16_t)(gl / 2);
    return true;
}

uint32_t crs_total_m(const course_t *c) { return c->loaded ? (uint32_t)c->p.n * c->p.step_m : 0; }

int16_t crs_grade_at(const crs_profile_t *p, float pos_m)
{
    if (!p->n || !p->step_m) return 0;
    if (pos_m < 0) pos_m = 0;
    uint32_t i = (uint32_t)(pos_m / p->step_m);
    if (i >= p->n) i = p->n - 1u;
    return p->g[i];
}

static void reset_run(course_t *c)
{
    c->done = false;
    c->want_dp = 0;
}

void crs_load(course_t *c, const crs_profile_t *p, float belt_m)
{
    c->p = *p;
    c->loaded = true;
    c->suspended = false;
    c->flatten = false;
    c->offset_m = (int32_t)c->par.start_m - (int32_t)belt_m;
    reset_run(c);
}

void crs_unload(course_t *c)
{
    if (c->loaded && c->sent_valid && c->sent_dp != 0) c->flatten = true;
    c->loaded = false;
    c->p.n = 0;
    reset_run(c);
}

void crs_set_params(course_t *c, const crs_params_t *par)
{
    bool was = c->par.enabled;
    c->par = *par;
    if (c->par.scale_pc > 200) c->par.scale_pc = 200;
    if (c->par.max_dp < 0) c->par.max_dp = 0;
    if (was && !par->enabled && c->sent_valid && c->sent_dp != 0) c->flatten = true;
    if (!was && par->enabled) {
        c->flatten = false;
        c->suspended = false;
    }
}

void crs_set_range(course_t *c, int16_t min_dp, int16_t max_dp, uint16_t step_dp)
{
    c->range_known = true;
    c->rmin = min_dp;
    c->rmax = max_dp;
    c->rstep = step_dp;
}

void crs_on_distance_reset(course_t *c)
{
    c->offset_m = (int32_t)c->par.start_m;
    reset_run(c);
}

void crs_set_position(course_t *c, float belt_m, uint32_t pos_m)
{
    c->offset_m = (int32_t)pos_m - (int32_t)belt_m;
    c->done = false;
}

void crs_resume(course_t *c) { c->suspended = false; }

void crs_on_link_lost(course_t *c)
{
    c->sent_valid = false;
    c->flatten = false;
}

void crs_note_sent(course_t *c, int16_t dp, uint32_t now)
{
    c->sent_valid = true;
    c->sent_dp = dp;
    c->sent_ms = now;
}

bool crs_on_status_incline(course_t *c, int16_t dp, uint32_t now)
{
    if (c->sent_valid && dp == c->sent_dp && now - c->sent_ms < CRS_ECHO_MS) return false;   // écho
    if (!c->loaded || !c->par.enabled) {
        c->sent_valid = false;   // inclinaison réglée ailleurs : on ne sait plus où elle est
        return false;
    }
    c->suspended = true;
    c->sent_valid = false;
    c->flatten = false;
    return true;
}

static int16_t quantum(const course_t *c)
{
    if (!c->range_known || c->rstep <= 5) return 5;   // au moins 0,5 %
    return c->rstep < 1000 ? (int16_t)c->rstep : 1000;   // pas absurde annoncé par le tapis
}

// Bornes : plage du tapis (0 % au plus bas si inconnue) et maximum choisi.
static void bounds(const course_t *c, int32_t *lo, int32_t *hi)
{
    *lo = c->range_known ? c->rmin : 0;
    *hi = c->par.max_dp;
    if (c->range_known && c->rmax < *hi) *hi = c->rmax;
    if (*lo > *hi) *lo = *hi;
}

static int32_t clamp_raw(const course_t *c, int32_t v)
{
    int32_t lo, hi;
    bounds(c, &lo, &hi);
    return v < lo ? lo : v > hi ? hi : v;
}

// Borné puis arrondi au pas, en restant dans les bornes.
static int16_t clamp_target(const course_t *c, int32_t v)
{
    int32_t lo, hi;
    bounds(c, &lo, &hi);
    v = clamp_raw(c, v);
    int32_t q = quantum(c);
    int32_t r = v >= 0 ? (v + q / 2) / q * q : -((-v + q / 2) / q * q);
    while (r > hi) r -= q;
    while (r < lo) r += q;
    if (r > hi) r = hi;
    return (int16_t)r;
}

void crs_tick(course_t *c, float belt_m, uint16_t speed_cs, bool moving, bool can_cmd, uint32_t now,
              crs_out_t *o)
{
    o->cmd = false;
    o->incline_dp = 0;
    bool gap_ok = !c->sent_valid || now - c->sent_ms >= CRS_MIN_GAP_MS;

    if (c->flatten) {
        if (moving && can_cmd && gap_ok) {
            c->flatten = false;
            o->cmd = true;
            o->incline_dp = clamp_target(c, 0);
        }
        return;
    }
    if (!c->loaded) return;

    int32_t pos = (int32_t)belt_m + c->offset_m;
    if (pos < 0) pos = 0;
    c->pos_m = pos;
    uint32_t total = crs_total_m(c);
    int32_t raw;
    if ((uint32_t)pos >= total) {
        c->done = true;
        raw = 0;   // fin du parcours : retour à plat
    } else {
        // Un peu d'avance : le plateau met quelques secondes à monter.
        float ahead = (float)speed_cs / 360.0f * 4.0f;   // 4 s de course
        if (ahead < 10) ahead = 10;
        raw = (int32_t)crs_grade_at(&c->p, (float)pos + ahead) * c->par.scale_pc / 100;
    }
    int16_t want = clamp_target(c, raw);
    c->want_dp = want;

    if (!c->par.enabled || c->suspended || !moving || !can_cmd || !gap_ok) return;
    if (c->sent_valid) {
        if (want == c->sent_dp) return;
        // Hystérésis : il faut s'écarter d'au moins ¾ de pas de la consigne en place.
        int32_t d = clamp_raw(c, raw) - c->sent_dp;
        if (d < 0) d = -d;
        if (d < quantum(c) * 3 / 4) return;
    }
    o->cmd = true;
    o->incline_dp = want;
}