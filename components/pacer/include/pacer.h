// Envoi des consignes de vitesse : alerte de 5 s avant toute hausse >= 0,5 km/h,
// baisses immédiates, anticipation de la hausse vers l'étape suivante
// (avance = 2 s + 1 s par 0,45 km/h, au plus la moitié de l'étape en cours).
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PACER_LEAD_BASE_MS 2000
#define PACER_RAMP_CS_PER_S 45

typedef struct {
    uint32_t step_id;          // change à chaque nouvelle étape
    uint16_t desired_cs;       // consigne de l'étape en cours (déjà bornée)
    bool next_valid;
    uint16_t next_cs;          // consigne de l'étape suivante (déjà bornée)
    bool remaining_known;
    uint32_t remaining_ms;     // temps restant dans l'étape en cours
    uint32_t step_total_ms;    // durée totale de l'étape (0 si inconnue)
    uint16_t max_cs;           // limite du moment (0 : non donnée) : abaissée, elle vaut aussi pour une hausse anticipée
} pacer_in_t;

typedef struct {
    bool send;
    uint16_t send_cs;
    bool warning;
    uint32_t warning_left_ms;
    uint16_t warning_cs;
    bool anticipated;          // l'envoi vise l'étape suivante
} pacer_out_t;

typedef struct {
    uint16_t last_sent_cs;
    bool presend_active;
    uint32_t presend_step;
    bool warn_active;
    bool warn_for_next;
    uint32_t warn_start_ms;
    uint16_t warn_cs;
    uint16_t warn_ref_cs;      // vitesse annoncée depuis 5 s au plus : nettement plus haut, l'alerte recommence
    uint32_t warn_step;        // step_id visé par l'alerte
} pacer_t;

// Après démarrage de la bande ou reprise : la consigne `sent_cs` vient d'être envoyée.
void pacer_reset(pacer_t *p, uint16_t sent_cs);
void pacer_tick(pacer_t *p, const pacer_in_t *in, uint32_t now, pacer_out_t *out);
uint32_t pacer_lead_ms(uint16_t from_cs, uint16_t to_cs, uint32_t step_total_ms);

#ifdef __cplusplus
}
#endif
