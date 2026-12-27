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

void hrreg_set_bounds(hrreg_t *r, uint16_t min_cs, uint16_t max_cs)
{
    if (!r->active) return;
    r->p.min_cs = min_cs;
    r->p.max_cs = max_cs < min_cs ? min_cs : max_cs;
    uint16_t v = clamp(r->speed_cs, r->p.min_cs, r->p.max_cs);
    if (v == r->speed_cs) return;
    r->speed_cs = v;
    r->sum = 0;
    r->n = 0;
    r->last_avg = 0;
    r->prev_avg = 0;
}

void hrreg_set_limit(hrreg_t *r, uint16_t limit_cs) { r->limit_cs = limit_cs; }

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
        r->prev_avg = 0;
        return r->speed_cs;
    }

    int avg = (int)((r->sum + r->n / 2) / r->n);
    r->prev_avg = r->last_avg;
    r->prev_cs = r->avg_cs;
    r->last_avg = (uint8_t)avg;
    // Vitesse réelle de la bande : la limite peut tenir la régulation sous la vitesse qu'elle voudrait.
    uint16_t belt = r->limit_cs && r->speed_cs > r->limit_cs ? r->limit_cs : r->speed_cs;
    r->avg_cs = belt;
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
    if (err < 0 && now - r->start_ms < r->p.rise_hold_ms) steps = 0;   // la FC monte encore
    if (err < 0 && steps > 0 && now - r->start_ms < r->p.gentle_ms) {
        // Période d'avant inconnue (prev_avg à 0) : on attend de pouvoir comparer.
        steps = r->prev_avg == 0 || avg - (int)r->prev_avg >= HR_RISING_BPM ? 0 : 1;
    }
    int delta = (err > 0 ? -steps : steps) * HR_STEP_CS;
    // Une baisse part de la vitesse réelle : sinon la bande ne ralentirait qu'après avoir « rendu » tout ce
    // que la limite a retenu (8 min constatées en simulation, FC trop haute).
    int v = (delta < 0 ? (int)belt : (int)r->speed_cs) + delta;
    // Bornes « FC min / max » : comme la limite, elles empêchent d'atteindre la cible, rien à apprendre.
    if (v < r->p.min_cs || v > r->p.max_cs) r->limited = true;
    v = clamp((uint16_t)(v < 0 ? 0 : v), r->p.min_cs, r->p.max_cs);
    if (delta > 0 && r->limit_cs && v > r->limit_cs) {
        r->limited = true;
        v = r->speed_cs > r->limit_cs ? r->speed_cs : r->limit_cs;
    }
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

static int dist_bpm(uint8_t a, uint8_t b) { return a > b ? a - b : b - a; }

// Droite v = v0 + pente × (FC − x0) par les mesures de course (run) ou de marche. false : aucune mesure
// à HRL_REACH_BPM au plus de cette FC. far : la droite est prolongée au-delà, avec au plus la pente courante.
static bool line_at(const hrlearn_t *l, bool run, bool far, uint8_t bpm, float *v, float *slope)
{
    float x0 = 0, v0 = 0, sxx = 0, sxy = 0;
    int n = 0, lo = 255, hi = 0;
    for (int i = 0; i < l->n; i++) {
        if ((l->cs[i] >= HRL_RUN_CS) != run) continue;
        x0 += l->bpm[i];
        v0 += l->cs[i];
        if (l->bpm[i] < lo) lo = l->bpm[i];
        if (l->bpm[i] > hi) hi = l->bpm[i];
        n++;
    }
    lo -= HRL_REACH_BPM;
    hi += HRL_REACH_BPM;
    if (n == 0 || (!far && ((int)bpm < lo || (int)bpm > hi))) return false;
    x0 /= (float)n;
    v0 /= (float)n;
    for (int i = 0; i < l->n; i++) {
        if ((l->cs[i] >= HRL_RUN_CS) != run) continue;
        float dx = (float)l->bpm[i] - x0;
        sxx += dx * dx;
        sxy += dx * ((float)l->cs[i] - v0);
    }
    // Mesures proches les unes des autres : leur pente ne veut rien dire, la pente courante l'emporte.
    float k = (sxy + HRL_SLOPE_W * HRL_SLOPE) / (sxx + HRL_SLOPE_W);
    if (k < HRL_SLOPE_MIN) k = HRL_SLOPE_MIN;
    if (k > HRL_SLOPE_MAX) k = HRL_SLOPE_MAX;
    *slope = k;
    *v = v0 + k * ((float)bpm - x0);
    // Loin au-dessus des mesures, une pente trop forte (peu de mesures) ferait partir trop vite.
    if ((int)bpm > hi && k > HRL_SLOPE) *v -= (k - HRL_SLOPE) * (float)((int)bpm - hi);
    return true;
}

static uint16_t keep_cs(float v, bool run)
{
    float lo = run ? HRL_RUN_CS : 100, hi = run ? 2500 : HRL_RUN_CS - 1;
    return (uint16_t)((v < lo ? lo : v > hi ? hi : v) + 0.5f);
}

void hrl_record(hrlearn_t *l, uint8_t bpm, uint16_t cs)
{
    if (!hrreg_valid_bpm(bpm) || cs < 100 || cs > 2500) return;
    bool run = cs >= HRL_RUN_CS;
    float v, k = HRL_SLOPE;
    if (line_at(l, run, false, bpm, &v, &k)) {
        // Les mesures voisines suivent la forme du moment : elles se rapprochent du quart de l'écart,
        // de moins en moins jusqu'à HRL_REACH_BPM.
        float e = (float)cs - v;
        for (int i = 0; i < l->n; i++) {
            int d = dist_bpm(l->bpm[i], bpm);
            if ((l->cs[i] >= HRL_RUN_CS) != run || d <= HRL_SAME_BPM || d >= HRL_REACH_BPM) continue;
            l->cs[i] = keep_cs((float)l->cs[i] + e * 0.25f * (float)(HRL_REACH_BPM - d) / HRL_REACH_BPM, run);
        }
    }
    int near = -1, dmin = 1000;
    for (int i = 0; i < l->n; i++) {
        int d = dist_bpm(l->bpm[i], bpm);
        if (d < dmin) {
            dmin = d;
            near = i;
        }
    }
    if (near >= 0 && dmin <= HRL_SAME_BPM) {
        if ((l->cs[near] >= HRL_RUN_CS) == run) {
            float at = (float)cs + k * ((float)l->bpm[near] - (float)bpm);   // ramenée à la FC retenue
            l->cs[near] = keep_cs((3.0f * (float)l->cs[near] + at) / 4.0f, run);
        } else {
            l->cs[near] = cs;   // même FC en marchant et en courant : la dernière mesure compte
        }
        return;
    }
    if (l->n == HRL_N) {   // plein : la mesure la plus proche est remplacée
        for (int i = near; i + 1 < l->n; i++) {
            l->bpm[i] = l->bpm[i + 1];
            l->cs[i] = l->cs[i + 1];
        }
        l->n--;
    }
    int j = l->n;
    while (j > 0 && l->bpm[j - 1] > bpm) {
        l->bpm[j] = l->bpm[j - 1];
        l->cs[j] = l->cs[j - 1];
        j--;
    }
    l->bpm[j] = bpm;
    l->cs[j] = cs;
    l->n++;
}

// Moyennes de la période qui vient de finir, FC toujours reçue ? (étapes de la montre perdues : la
// régulation ne tourne plus ; FC coupée : les moyennes ne sont effacées qu'à la période suivante)
static bool recent(const hrreg_t *r, uint32_t now)
{
    return now - r->last_corr_ms <= HR_PERIOD_MS + HR_STALE_MS && hrreg_hr_fresh(r, now);
}

bool hrreg_settled(const hrreg_t *r, uint32_t now, uint16_t *cs)
{
    if (!r->active || !recent(r, now) || r->last_avg == 0 || r->prev_avg == 0 || now - r->start_ms < HRL_SETTLED_MS) return false;
    float over = (float)(r->last_avg + r->prev_avg) / 2.0f - (float)r->p.target_bpm;
    float v = (float)(r->avg_cs + r->prev_cs) / 2.0f - HRL_SLOPE * over;
    if (v < 100 || v > 2500) return false;
    *cs = (uint16_t)(v + 0.5f);
    return true;
}

uint16_t hrl_lookup(const hrlearn_t *l, uint8_t bpm)
{
    float v, k;
    if (!line_at(l, true, false, bpm, &v, &k) && !line_at(l, false, false, bpm, &v, &k)) {
        // Loin des mesures : droite de course prolongée, tant qu'elle reste une vitesse de course.
        if (!line_at(l, true, true, bpm, &v, &k) || v < HRL_RUN_CS) return 0;
    }
    return v < 100 ? 0 : v > 2500 ? 2500 : round10((int)(v + 0.5f));
}

void hrs_on_hr(hrsteady_t *h, uint8_t bpm)
{
    if (h->cs == 0 || h->done || !hrreg_valid_bpm(bpm)) return;
    h->sum += bpm;
    h->n++;
}

bool hrs_tick(hrsteady_t *h, uint16_t cs, uint32_t now, uint8_t *bpm)
{
    if (cs != h->cs) {
        memset(h, 0, sizeof *h);
        h->cs = cs;
        h->since_ms = h->period_ms = now;
        return false;
    }
    if (cs == 0 || h->done || now - h->period_ms < HR_PERIOD_MS) return false;
    if (h->n >= HR_MIN_SAMPLES) {
        if (h->n_avg == 4) {
            memmove(h->avg, h->avg + 1, 3);
            h->n_avg = 3;
        }
        h->avg[h->n_avg++] = (uint8_t)((h->sum + h->n / 2) / h->n);
    } else {
        h->n_avg = 0;   // FC absente : il faut à nouveau deux minutes de mesures
    }
    h->sum = h->n = 0;
    h->period_ms = now;
    if (h->n_avg < 4 || now - h->since_ms < HRS_MIN_MS) return false;
    int last = h->avg[2] + h->avg[3], d = last - h->avg[0] - h->avg[1];
    if (d < -2 * HRS_DRIFT_BPM || d > 2 * HRS_DRIFT_BPM) return false;   // encore en train de bouger
    *bpm = (uint8_t)((last + 1) / 2);
    h->done = true;
    return true;
}

bool hrreg_period(const hrreg_t *r, uint32_t now, uint8_t *bpm, uint16_t *cs)
{
    if (!r->active || r->last_corr_ms != now || r->last_avg == 0) return false;
    *bpm = r->last_avg;
    *cs = r->avg_cs;
    return true;
}

bool hrreg_learnable(const hrreg_t *r, uint32_t now, uint8_t *bpm, uint16_t *cs)
{
    if (!r->active || !recent(r, now) || r->last_avg == 0 || (int32_t)(now - r->start_ms) < HRL_MIN_MS) return false;
    int err = (int)r->last_avg - (int)r->p.target_bpm;
    if (err < -HR_DEADBAND_BPM || err > HR_DEADBAND_BPM || r->last_change_steps != 0) return false;
    *bpm = r->last_avg;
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
        if (*s == ':' && s[1] >= '0' && s[1] <= '3') s += 2;   // sauvegarde de la v0.1.9-35 : compteur ignoré
        if (!nb || !nc || bpm > 255 || !hrreg_valid_bpm((uint8_t)bpm) || cs < 100 || cs > 2500 || l->n >= HRL_N) goto bad;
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