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

// ---------- vitesse de départ apprise (profil d'une montre) ----------
// Fin d'une étape à cible FC tenue au moins HRL_MIN_MS, dont la dernière période est restée dans
// la zone morte : la vitesse du moment est retenue pour cette FC. Au départ d'une étape FC suivante,
// la vitesse apprise remplace la vitesse du moment (bornée ensuite par FC min/max et la limite ;
// une hausse de 0,5 km/h ou plus garde son alerte de 5 s).
#define HRL_N       6        // FC retenues par profil
#define HRL_MIN_MS  300000   // étape FC d'au moins 5 min (maintien compris)
#define HRL_SAME_BPM 2       // même FC : moyenne glissante (3/4 ancienne, 1/4 nouvelle)
#define HRL_SPAN_BPM 30      // interpolation entre deux FC retenues distantes d'au plus 30 bpm
#define HRL_NEAR_BPM 10      // sinon, FC retenue la plus proche à 10 bpm au plus, corrigée de la pente de hrreg

typedef struct {
    uint8_t n;
    uint8_t bpm[HRL_N];      // croissantes
    uint16_t cs[HRL_N];
} hrlearn_t;

void hrl_clear(hrlearn_t *l);
bool hrl_valid(const hrlearn_t *l);                     // relu de la flash : cohérent ?
void hrl_record(hrlearn_t *l, uint8_t bpm, uint16_t cs);
uint16_t hrl_lookup(const hrlearn_t *l, uint8_t bpm);   // 0 : rien d'appris près de cette FC
// Restauration : table relue d'un texte « 125:800,135:980 » (bpm:centièmes de km/h). false si illisible
// ou incohérent (la table est alors vide).
bool hrl_parse(hrlearn_t *l, const char *s);
// Régulation en cours apprenable maintenant ? (durée, dernière moyenne dans la zone morte)
bool hrreg_learnable(const hrreg_t *r, uint32_t now, uint8_t *bpm, uint16_t *cs);

#ifdef __cplusplus
}
#endif
