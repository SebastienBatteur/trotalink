// Séances saisies sur la page web : analyse du texte et déroulement (paliers vitesse ou FC,
// départ et reprise annoncés 5 s avant, temps figé pendant une suspension, anticipation).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "hrreg.h"
#include "pacer.h"
#include "safety.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WK_MAX_STEPS 40

typedef enum { WK_SPEED = 0, WK_HR = 1 } wk_kind_t;

typedef struct {
    uint32_t dur_s;
    wk_kind_t kind;
    uint16_t speed_cs;                       // WK_SPEED
    uint8_t hr_bpm;                          // WK_HR
    uint16_t hr_start_cs, hr_min_cs, hr_max_cs;
} wk_step_t;

typedef struct {
    wk_step_t steps[WK_MAX_STEPS];
    uint8_t n;
} workout_t;

// Une étape par ligne (ou séparées par ';') : « durée cible »
//   durée : « mm:ss », « h:mm:ss » ou secondes
//   cible : « 10.3 » ou « 10,3 » (km/h), « 5:50 » (allure /km),
//           « fc 135 9.5 8 11.5 » (cible, départ, min, max en km/h)
// Retourne true si tout est valide ; sinon err contient « ligne N : … ».
bool workout_parse(const char *text, workout_t *w, char *err, int err_len);
uint32_t workout_total_s(const workout_t *w);
uint16_t workout_pace_to_cs(uint32_t sec_per_km);

typedef enum {
    RS_IDLE = 0,
    RS_STARTING,     // alerte avant le départ de la bande
    RS_RUNNING,
    RS_SUSPENDED,
    RS_RESUMING,     // alerte avant la reprise
    RS_DONE,
} runner_state_t;

typedef struct {
    bool cmd_start;           // Start/Resume
    bool cmd_stop;
    bool cmd_speed;
    uint16_t speed_cs;
    bool warning;
    uint32_t warning_left_ms;
    uint16_t warning_cs;
} runner_out_t;

typedef struct {
    workout_t w;
    runner_state_t state;
    uint8_t idx;
    uint32_t step_elapsed_ms;
    uint32_t last_tick_ms;
    uint32_t phase_start_ms;      // début de l'alerte en cours
    uint32_t suspended_at_ms;
    uint32_t step_id;
    pacer_t pacer;
    hrreg_t hr;
    uint16_t current_cs;          // dernière consigne envoyée
    uint16_t start_warn_cs;       // vitesse annoncée avant un départ ou une reprise (0 : pas d'alerte)
    bool hr_reached;              // étape FC : la vitesse voulue a été atteinte (no_hr_hold)
} runner_t;

void runner_init(runner_t *r);
void runner_begin(runner_t *r, const workout_t *w, uint32_t now);
void runner_suspend(runner_t *r, uint32_t now);
void runner_resume(runner_t *r, uint32_t now);
void runner_abort(runner_t *r);                  // STOP : la commande d'arrêt est envoyée ailleurs
void runner_on_hr(runner_t *r, uint8_t bpm, uint32_t now);
void runner_tick(runner_t *r, const safety_t *s, uint32_t now, runner_out_t *out);
// Consigne ramenée à la limite au moment de l'envoi : si la limite remonte, la hausse sera à nouveau annoncée.
void runner_set_capped(runner_t *r, uint16_t cs);
bool runner_active(const runner_t *r);
uint32_t runner_elapsed_total_s(const runner_t *r);
const char *runner_state_name(runner_state_t st);

#ifdef __cplusplus
}
#endif
