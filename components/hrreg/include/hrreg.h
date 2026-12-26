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
    uint32_t rise_hold_ms;    // pas de hausse avant ce délai (0 : aucun) ; les baisses, elles, partent
    uint32_t gentle_ms;       // hausses douces jusqu'à ce délai (0 : non) : 0,1 km/h au plus, aucune si la FC monte encore
} hrreg_params_t;

typedef struct {
    hrreg_params_t p;
    bool active;
    uint32_t start_ms, last_corr_ms, last_hr_ms;
    uint16_t speed_cs;
    uint32_t sum;
    uint16_t n;
    uint8_t last_avg;         // moyenne de la dernière période (affichage)
    uint16_t avg_cs;          // vitesse pendant cette période
    uint8_t prev_avg;         // période d'avant : moyenne et vitesse
    uint16_t prev_cs;
    int8_t last_change_steps; // dernière correction en pas de 0,1 km/h (affichage)
    uint16_t limit_cs;        // limite de vitesse du moment (0 : aucune), donnée avant chaque hrreg_tick
    bool limited;             // une hausse voulue a été bloquée par cette limite
} hrreg_t;

_Static_assert(HR_MAX_STEP_CS < 50, "une correction FC doit rester sous le seuil d'alerte");

void hrreg_start(hrreg_t *r, const hrreg_params_t *p, uint32_t now);
void hrreg_stop(hrreg_t *r);
// Bornes changées en cours d'étape : consigne ramenée entre elles tout de suite, mesures recommencées si elle change.
void hrreg_set_bounds(hrreg_t *r, uint16_t min_cs, uint16_t max_cs);
// Limite de vitesse du moment : la régulation ne monte pas au-dessus, et une baisse part de la vitesse réelle.
void hrreg_set_limit(hrreg_t *r, uint16_t limit_cs);
// Pause (séance suspendue) : décale les échéances de la durée de la pause.
void hrreg_shift(hrreg_t *r, uint32_t paused_ms);
bool hrreg_valid_bpm(uint8_t bpm);
void hrreg_on_hr(hrreg_t *r, uint8_t bpm, uint32_t now);
// Retourne la consigne courante (après correction éventuelle).
uint16_t hrreg_tick(hrreg_t *r, uint32_t now);
bool hrreg_hr_fresh(const hrreg_t *r, uint32_t now);

// ---------- vitesse de départ apprise (profil d'une montre) ----------
// Mesures (FC, vitesse) d'une personne, et la droite qui passe au mieux par elles : à effort modéré,
// la FC monte à peu près en proportion de la vitesse. La pente part d'une valeur courante (10 bpm par
// km/h) et s'ajuste quand les mesures sont assez écartées. Deux sources : fin d'une étape à cible FC
// tenue (hrreg_learnable) et allure stable (hrs_tick). La droite donne la vitesse de départ d'une étape
// FC (bornée ensuite par FC min/max et la limite ; une hausse de 0,5 km/h ou plus garde son alerte).
#define HRL_N       6        // mesures retenues par profil
#define HRL_MIN_MS  300000   // étape FC d'au moins 5 min (maintien compris)
#define HRL_SAME_BPM 2       // même FC : moyenne glissante (3/4 ancienne, 1/4 nouvelle)
#define HRL_REACH_BPM 15     // mesures voisines ; au-delà, la droite de course est prolongée (hrl_lookup)
#define HRL_RUN_CS  700      // course à partir de 7 km/h : marche et course ont chacune leur droite
#define HRL_SLOPE   10.0f    // pente courante : 0,10 km/h par bpm (10 bpm par km/h)
#define HRL_SLOPE_MIN 5.0f
#define HRL_SLOPE_MAX 20.0f
#define HRL_SLOPE_W 150.0f   // poids de la pente courante (2 mesures à 17 bpm d'écart : moitié-moitié)

typedef struct {
    uint8_t n;
    uint8_t bpm[HRL_N];      // croissantes
    uint16_t cs[HRL_N];
} hrlearn_t;

// Étape FC partie d'une vitesse apprise : mesurée à sa fin même si la FC n'est pas dans la zone morte,
// d'après la FC et la vitesse de la dernière minute (hrreg_settled). La droite se corrige ainsi seule.
#define HRL_SETTLED_MS  225000  // étape d'environ 4 min au moins
// La FC met plusieurs minutes à suivre la bande : partie d'une vitesse apprise, pas de hausse trop tôt
// (vu le 2026-12-18 : +0,3 km/h à 90 s, FC encore en montée, 133 bpm pour une cible de 125).
#define HRL_RISE_MS     180000
// Puis hausses douces jusqu'à 10 min (vu le 2026-12-26 : +1 km/h entre 3 et 5 min, FC encore en montée, 146 bpm à
// la 9e minute pour une cible de 135).
#define HRL_GENTLE_MS   600000
#define HR_RISING_BPM   2       // FC qui monte encore : au moins 2 bpm de plus que la période d'avant
// Étape FC de plus de 20 min : mesure = moyennes entre la 10e et la 20e minute. À la fin, la fatigue a fait baisser la
// vitesse (2026-12-26 : 9,8 km/h vers 15 min, 8,6 après 70 min, même FC).
#define HRL_LONG_FROM_MS 600000
#define HRL_LONG_TO_MS  1200000
#define HRL_LONG_MIN_N  10      // périodes de 30 s utilisables au moins (sur 20)
#define HRL_LONG_ERR_BPM 6      // FC moyenne à 6 bpm au plus de la cible

void hrl_clear(hrlearn_t *l);
bool hrl_valid(const hrlearn_t *l);                     // relu de la flash : cohérent ?
void hrl_record(hrlearn_t *l, uint8_t bpm, uint16_t cs);
uint16_t hrl_lookup(const hrlearn_t *l, uint8_t bpm);   // vitesse sur la droite ; 0 : aucune mesure utilisable
// Restauration : table relue d'un texte « 125:800,135:980 » (bpm:centièmes de km/h). false si illisible
// ou incohérent (la table est alors vide).
bool hrl_parse(hrlearn_t *l, const char *s);
// Vitesse qui tiendrait la cible, d'après la dernière minute. false : étape trop courte ou FC absente.
bool hrreg_settled(const hrreg_t *r, uint32_t now, uint16_t *cs);
// Une période vient de finir à cet instant, avec une FC valable : *bpm et *cs = ses moyennes.
bool hrreg_period(const hrreg_t *r, uint32_t now, uint8_t *bpm, uint16_t *cs);
// Régulation en cours apprenable maintenant ? (durée, dernière moyenne dans la zone morte)
// *bpm : FC moyenne de la dernière période (pas la cible).
bool hrreg_learnable(const hrreg_t *r, uint32_t now, uint8_t *bpm, uint16_t *cs);

// FC stabilisée à une vitesse constante (étape d'allure) : une mesure par palier, dès que la FC ne bouge
// plus (la dérive due à la fatigue vient après).
#define HRS_MIN_MS    210000   // palier d'environ 4 min, départ et montée en vitesse déduits
#define HRS_DRIFT_BPM 2        // écart entre les deux dernières minutes

typedef struct {
    uint16_t cs;               // vitesse du palier, 0 : aucun
    bool done;                 // mesure déjà prise sur ce palier
    uint32_t since_ms, period_ms;
    uint32_t sum, n;
    uint8_t avg[4];           // moyennes des dernières périodes de 30 s
    uint8_t n_avg;
} hrsteady_t;

void hrs_on_hr(hrsteady_t *h, uint8_t bpm);
// cs : vitesse du moment si le palier compte (bande à la consigne, tapis à plat), 0 sinon.
// true une fois par palier, quand la FC est stable : *bpm = moyenne de la dernière minute.
bool hrs_tick(hrsteady_t *h, uint16_t cs, uint32_t now, uint8_t *bpm);

#ifdef __cplusplus
}
#endif
