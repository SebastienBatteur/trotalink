#include "hrreg.h"
#include <string.h>

static uint16_t clamp(uint16_t v, uint16_t lo, uint16_t hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void hrreg_start(hrreg_t *r, const hrreg_params_t *p, uint32_t now)
{
    memset(r, 0, sizeof(*r));
    r->p = *p;
    if (r->p.max_cs < r->p.min_cs) r->p.max_cs = r->p.min_cs;
    r->active = true;
    r->start_ms = now;
    r->last_corr_ms = now + HR_HOLD_MS - HR_PERIOD_MS;  // 1re correction à la fin du maintien
    r->last_hr_ms = now - HR_STALE_MS - 1;
    r->speed_cs = clamp(p->start_cs, r->p.min_cs, r->p.max_cs);
}

void hrreg_stop(hrreg_t *r) { r->active = false; }

void hrreg_shift(hrreg_t *r, uint32_t d)
{
    r->start_ms += d;
    r->last_corr_ms += d;
    r->sum = 0;
    r->n = 0;
}

bool hrreg_valid_bpm(uint8_t bpm) { return bpm >= 35 && bpm <= 225; }

void hrreg_on_hr(hrreg_t *r, uint8_t bpm, uint32_t now)
{
    if (!r->active || !hrreg_valid_bpm(bpm)) return;
    r->last_hr_ms = now;
    r->sum += bpm;
    r->n++;
}

bool hrreg_hr_fresh(const hrreg_t *r, uint32_t now)
{
    return (now - r->last_hr_ms) <= HR_STALE_MS;
}

uint16_t hrreg_tick(hrreg_t *r, uint32_t now)
{
    if (!r->active) return r->speed_cs;
    if ((int32_t)(now - (r->last_corr_ms + HR_PERIOD_MS)) < 0) return r->speed_cs;

    if (!hrreg_hr_fresh(r, now) || r->n < HR_MIN_SAMPLES) {
        // FC absente ou trop rare : on ne touche pas à la vitesse et on attend
        // une période complète de mesures valides.
        r->sum = 0;
        r->n = 0;
        r->last_corr_ms = now;
        r->last_change_steps = 0;
        r->last_avg = 0;   // pas de moyenne valide pour cette période
        return r->speed_cs;
    }

    int avg = (int)((r->sum + r->n / 2) / r->n);
    r->last_avg = (uint8_t)avg;
    r->sum = 0;
    r->n = 0;
    r->last_corr_ms = now;

    int err = avg - (int)r->p.target_bpm;     // > 0 : trop haut -> ralentir
    int aerr = err < 0 ? -err : err;
    int steps = 0;
    if (aerr > HR_DEADBAND_BPM) {
        steps = aerr / HR_BPM_PER_STEP;
        if (steps < 1) steps = 1;
        if (steps * HR_STEP_CS > HR_MAX_STEP_CS) steps = HR_MAX_STEP_CS / HR_STEP_CS;
    }
    int delta = (err > 0 ? -steps : steps) * HR_STEP_CS;
    int v = (int)r->speed_cs + delta;
    if (v < r->p.min_cs) v = r->p.min_cs;
    if (v > r->p.max_cs) v = r->p.max_cs;
    r->last_change_steps = (int8_t)((v - (int)r->speed_cs) / HR_STEP_CS);
    r->speed_cs = (uint16_t)v;
    return r->speed_cs;
}


// ---------- vitesse de départ apprise ----------

static uint16_t round10(int v)
{
    if (v < 0) v = 0;
    return (uint16_t)((v + 5) / 10 * 10);
}

void hrl_clear(hrlearn_t *l) { memset(l, 0, sizeof *l); }

bool hrl_valid(const hrlearn_t *l)
{
    if (l->n > HRL_N) return false;
    for (int i = 0; i < l->n; i++) {
        if (!hrreg_valid_bpm(l->bpm[i]) || l->cs[i] < 100 || l->cs[i] > 2500) return false;
        if (i && l->bpm[i] <= l->bpm[i - 1]) return false;
    }
    return true;
}

void hrl_record(hrlearn_t *l, uint8_t bpm, uint16_t cs)
{
    if (!hrreg_valid_bpm(bpm) || cs < 100 || cs > 2500) return;
    cs = round10(cs);
    int near = -1, dmin = 1000;
    for (int i = 0; i < l->n; i++) {
        int d = l->bpm[i] > bpm ? l->bpm[i] - bpm : bpm - l->bpm[i];
        if (d < dmin) {
            dmin = d;
            near = i;
        }
    }
    if (near >= 0 && dmin <= HRL_SAME_BPM) {
        l->cs[near] = round10((3 * (int)l->cs[near] + (int)cs) / 4);
        return;
    }
    if (l->n == HRL_N) {   // plein : la FC retenue la plus proche est remplacée
        for (int i = near; i + 1 < l->n; i++) {
            l->bpm[i] = l->bpm[i + 1];
            l->cs[i] = l->cs[i + 1];
        }
        l->n--;
    }
    int k = l->n;
    while (k > 0 && l->bpm[k - 1] > bpm) {
        l->bpm[k] = l->bpm[k - 1];
        l->cs[k] = l->cs[k - 1];
        k--;
    }
    l->bpm[k] = bpm;
    l->cs[k] = cs;
    l->n++;
}

uint16_t hrl_lookup(const hrlearn_t *l, uint8_t bpm)
{
    int lo = -1, hi = -1;
    for (int i = 0; i < l->n; i++) {
        if (l->bpm[i] <= bpm) lo = i;
        if (l->bpm[i] >= bpm && hi < 0) hi = i;
    }
    if (lo >= 0 && hi >= 0) {
        if (lo == hi) return l->cs[lo];
        int span = l->bpm[hi] - l->bpm[lo];
        if (span <= HRL_SPAN_BPM) {
            int v = l->cs[lo] + ((int)l->cs[hi] - (int)l->cs[lo]) * (bpm - l->bpm[lo]) / span;
            return round10(v);
        }
    }
    // Plus proche à HRL_NEAR_BPM au plus, corrigée comme hrreg : 0,1 km/h par 3 bpm d'écart.
    int best = -1, dmin = HRL_NEAR_BPM + 1;
    for (int i = 0; i < l->n; i++) {
        int d = l->bpm[i] > bpm ? l->bpm[i] - bpm : bpm - l->bpm[i];
        if (d < dmin) {
            dmin = d;
            best = i;
        }
    }
    if (best < 0) return 0;
    int v = (int)l->cs[best] + ((int)bpm - (int)l->bpm[best]) * HR_STEP_CS / HR_BPM_PER_STEP;
    return v < 100 ? 0 : round10(v);
}

bool hrreg_learnable(const hrreg_t *r, uint32_t now, uint8_t *bpm, uint16_t *cs)
{
    if (!r->active || r->last_avg == 0 || (int32_t)(now - r->start_ms) < HRL_MIN_MS) return false;
    int err = (int)r->last_avg - (int)r->p.target_bpm;
    if (err < -HR_DEADBAND_BPM || err > HR_DEADBAND_BPM || r->last_change_steps != 0) return false;
    *bpm = r->p.target_bpm;
    *cs = r->speed_cs;
    return true;
}

bool hrl_parse(hrlearn_t *l, const char *s)
{
    hrl_clear(l);
    if (!s) return false;
    while (*s) {
        unsigned bpm = 0, cs = 0;
        int nb = 0, nc = 0;
        while (*s >= '0' && *s <= '9' && nb < 4) bpm = bpm * 10 + (unsigned)(*s++ - '0'), nb++;
        if (*s++ != ':') goto bad;
        while (*s >= '0' && *s <= '9' && nc < 5) cs = cs * 10 + (unsigned)(*s++ - '0'), nc++;
        if (!nb || !nc || bpm < 40 || bpm > 230 || cs < 100 || cs > 2500 || l->n >= HRL_N) goto bad;
        if (l->n && bpm <= l->bpm[l->n - 1]) goto bad;   // croissantes, comme la table
        l->bpm[l->n] = (uint8_t)bpm;
        l->cs[l->n] = (uint16_t)cs;
        l->n++;
        if (*s == ',') s++;
        else if (*s) goto bad;
    }
    if (hrl_valid(l)) return true;
bad:
    hrl_clear(l);
    return false;
}