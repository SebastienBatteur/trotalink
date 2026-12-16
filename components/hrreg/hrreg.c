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
