// Parcours : inclinaison du tapis d'après le profil d'un GPX / TCX chargé dans la page.
// La page calcule les pentes (un point tous les step_m mètres, lissées) ; ce composant place le
// coureur sur le profil avec la distance de la bande et décide des consignes d'inclinaison.
// Sans Bluetooth : testé sur PC.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CRS_MAX_PTS 1000
#define CRS_MIN_GAP_MS 5000      // au plus une consigne toutes les 5 s
#define CRS_ECHO_MS 3000         // écho de notre consigne en Status 0x06
#define CRS_DEF_MAX_DP 60        // inclinaison max par défaut : 6 %

typedef struct {
    uint16_t step_m;             // longueur d'un tronçon
    uint16_t n;                  // nombre de tronçons
    int8_t g[CRS_MAX_PTS];       // pente de chaque tronçon, 0,1 % (±12,7 %)
} crs_profile_t;

typedef struct {
    uint8_t scale_pc;            // intensité : 100 = pente réelle, 50 = moitié… (0 à 200)
    int16_t max_dp;              // inclinaison max choisie (0,1 %)
    uint32_t start_m;            // départ sur le parcours (m), pris à chaque remise à zéro de la distance
    bool enabled;                // suivi de l'inclinaison actif
} crs_params_t;

typedef struct {
    crs_profile_t p;
    crs_params_t par;
    bool loaded;
    bool suspended;              // inclinaison changée à la console : on ne se bat pas
    bool done;                   // fin du parcours atteinte
    int32_t offset_m;            // position = distance de la bande + offset
    // plage du tapis
    bool range_known;
    int16_t rmin, rmax;
    uint16_t rstep;
    // consignes
    int16_t want_dp;             // cible du moment (affichée)
    int32_t pos_m;               // position du moment (affichée)
    bool sent_valid;
    int16_t sent_dp;
    uint32_t sent_ms;
    bool flatten;                // ramener à 0 dès que possible (suivi coupé, parcours retiré)
} course_t;

typedef struct {
    bool cmd;
    int16_t incline_dp;
} crs_out_t;

void crs_init(course_t *c, const crs_params_t *par);
void crs_default_params(crs_params_t *par);

// Profil : texte « step=21&g=0a0bff…&… » (g : un octet signé en hexadécimal par tronçon).
// Les autres champs sont ignorés. Retourne false avec un message si le texte est invalide.
bool crs_parse(const char *body, crs_profile_t *p, char *err, size_t err_len);

void crs_load(course_t *c, const crs_profile_t *p, float belt_m);   // position 0 + départ maintenant
void crs_unload(course_t *c);
void crs_set_params(course_t *c, const crs_params_t *par);
void crs_set_range(course_t *c, int16_t min_dp, int16_t max_dp, uint16_t step_dp);
void crs_on_distance_reset(course_t *c);                     // nouvelle course : position = départ
void crs_set_position(course_t *c, float belt_m, uint32_t pos_m);   // « recaler »
void crs_resume(course_t *c);                                // reprise après un geste console
void crs_on_link_lost(course_t *c);                          // inclinaison du tapis inconnue
void crs_note_sent(course_t *c, int16_t dp, uint32_t now);   // appelé à l'envoi effectif

// Status 0x06 reçu : retourne true si c'est un geste à la console (le suivi est alors suspendu).
bool crs_on_status_incline(course_t *c, int16_t dp, uint32_t now);

// belt_m : distance de la bande ; moving : la bande tourne ; can_cmd : tapis prêt et commandable.
void crs_tick(course_t *c, float belt_m, uint16_t speed_cs, bool moving, bool can_cmd, uint32_t now,
              crs_out_t *o);

uint32_t crs_total_m(const course_t *c);
int16_t crs_grade_at(const crs_profile_t *p, float pos_m);   // pente du tronçon (0,1 %)

#ifdef __cplusplus
}
#endif
