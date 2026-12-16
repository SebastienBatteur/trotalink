// Régulation de la vitesse sur une cible de fréquence cardiaque.
// Vitesse de départ tenue HR_HOLD_MS, puis une correction par période sur la FC moyenne :
// rien si |écart| <= 3 bpm, sinon 0,1 km/h par tranche de 3 bpm, au plus 0,4 km/h.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HR_HOLD_MS        90000
#define HR_PERIOD_MS      30000
#define HR_DEADBAND_BPM   3
#define HR_BPM_PER_STEP   3
#define HR_STEP_CS        10
#define HR_MAX_STEP_CS    40     // < 0,5 km/h : jamais d'alerte pour une correction
#define HR_STALE_MS       5000
#define HR_MIN_SAMPLES    15     // au moins la moitié de la période (1 mesure/s)

typedef struct {
    uint8_t target_bpm;
    uint16_t start_cs, min_cs, max_cs;
} hrreg_params_t;

typedef struct {
    hrreg_params_t p;
    bool active;
    uint32_t start_ms, last_corr_ms, last_hr_ms;
    uint16_t speed_cs;
    uint32_t sum;
    uint16_t n;
    uint8_t last_avg;         // moyenne de la dernière période (affichage)
    int8_t last_change_steps; // dernière correction en pas de 0,1 km/h (affichage)
} hrreg_t;

_Static_assert(HR_MAX_STEP_CS < 50, "une correction FC doit rester sous le seuil d'alerte");

void hrreg_start(hrreg_t *r, const hrreg_params_t *p, uint32_t now);
void hrreg_stop(hrreg_t *r);
// Pause (séance suspendue) : décale les échéances de la durée de la pause.
void hrreg_shift(hrreg_t *r, uint32_t paused_ms);
bool hrreg_valid_bpm(uint8_t bpm);
void hrreg_on_hr(hrreg_t *r, uint8_t bpm, uint32_t now);
// Retourne la consigne courante (après correction éventuelle).
uint16_t hrreg_tick(hrreg_t *r, uint32_t now);
bool hrreg_hr_fresh(const hrreg_t *r, uint32_t now);

#ifdef __cplusplus
}
#endif
