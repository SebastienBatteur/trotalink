// Chef d'orchestre : séance web, suivi montre, sécurité, footpod, historique.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "course.h"
#include "ftms.h"
#include "watchstep.h"

void control_init(void);
void control_start_task(void);

// Événements Bluetooth / relais (appelés depuis leurs tâches, prennent le verrou).
void control_on_tm_link(bool up);
void control_on_tm_ready(void);
void control_on_range(const ftms_speed_range_t *r);
void control_on_incline_range(const ftms_incline_range_t *r);
void control_on_features(const ftms_feature_t *f);
void control_on_tm_data(const ftms_treadmill_data_t *d);
void control_on_tm_status(const ftms_status_t *s);
void control_on_hr(uint8_t bpm);
void control_on_step(const ws_msg_t *m);
void control_on_cp_response(uint8_t op, uint8_t result);
// Identification de la montre : message 'I' du champ (par le relais), ou adresse d'identité publique
// ou statique de la montre sur la liaison footpod (NULL : adresse privée, inutilisable).
void control_on_watch_ident(const ws_ident_t *m);
void control_on_watch_addr(const uint8_t addr[6]);
// HELLO du relais : champ connecté, n° de sa connexion (0 : ancien relais, inconnu).
void control_on_relay_field(bool connected, uint8_t seq);
void control_on_tm_addr(const uint8_t addr[6]);
// Device Information du tapis : idx = DIS_* ; idx < 0 : lecture finie (ou service absent).
void control_on_dis(int idx, const char *s);

// Commandes utilisateur (page web, console série, bouton BOOT).
void control_stop(const char *source);
bool control_start_workout(const char *text, char *err, int err_len);
// false : refusée (tapis pas prêt, suivi de la montre).
bool control_resume(void);
bool control_follow(bool on);   // false : refusé (essai du matériel en cours)
// Assistant « Essai du matériel » (page : /api/essai) : start, answer, skip, resume, abort, ping.
bool control_essai(const char *body, char *msg, int msg_len);
void control_manual_arm(void);
void control_manual_start(void);
void control_manual_speed(uint16_t cs);
void control_set_settings(const void *settings /* settings_t */);
bool control_can_update(char *why, int why_len);
// Début d'une mise à jour (l'une ou l'autre carte), refusé comme control_can_update : Bluetooth coupé (tapis et
// montre), réglages, profils, séances et suivi refusés. Le relais l'entretient (HELLO, octet 14 : control_update_seen) ;
// fini s'il annonce qu'il n'y en a plus, ou s'il se tait 15 s, sans transfert en cours (control_update_tick).
bool control_update_begin(char *why, int why_len);
void control_update_seen(bool updating);
void control_update_tick(uint32_t now);
bool control_updating(void);
// Remise à zéro complète de cette carte : efface toute la NVS (réglages, limite de vitesse,
// appairage de la montre, sel d'identification, parcours) puis redémarre ~1 s plus tard (le temps de
// répondre). Refusée comme une mise à jour (bande en marche, séance, essai) ou pendant une mise à jour.
bool control_factory_reset(const char *source, char *why, int why_len);
// Parcours (inclinaison) : texte du profil (vide = retirer), réglages.
bool control_course_load(const char *body, char *err, int err_len);
void control_course_params(const crs_params_t *par, bool set_pos, uint32_t pos_m);
// Profils par montre (page : /api/profile). Identifiants salés « m-… ».
bool control_profile(const char *body, char *msg, int n);   // op=edit|unlearn|del|lock
bool control_profile_edit(const char *id, const char *name, uint16_t limit_cs, uint16_t open_cs, uint16_t hr_min_cs,
                          uint16_t hr_max_cs, char *msg, int n);
bool control_profile_unlearn(const char *id, char *msg, int n);
bool control_profile_delete(const char *id, char *msg, int n);
bool control_profile_lock(const char *id, char *msg, int n);   // id vide : la première montre connectée
int control_profiles_json(char *b, size_t bn, uint16_t *rev);
