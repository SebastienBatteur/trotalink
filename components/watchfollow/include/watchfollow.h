// Suivi de l'entraînement lancé sur la montre (messages d'étape reçus du relais).
// Voir CLAUDE.md, « Suivi de la montre ».
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "hrreg.h"
#include "pacer.h"
#include "safety.h"
#include "watchstep.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WF_LOST_MS 15000
#define WF_RETARGET_MS 6000   // la montre change la cible, puis l'index environ 1 s après : une seule étape
#define WF_FLAT_DP 10         // 1 % au plus : compte comme à plat (au-delà, la FC ne vaut plus pour la vitesse)
#define WF_FLAT_MS 180000     // étape FC : à plat depuis 3 min au moins pour retenir la vitesse

typedef enum {
    WF_DISARMED = 0,
    WF_ARMED,        // attend que le chrono de la montre soit lancé
    WF_STARTING,     // alerte avant le départ
    WF_RUNNING,      // suit les étapes
    WF_FREE,         // course libre : la console règle tout
    WF_PAUSED,       // chrono arrêté sur la montre : bande en pause
    WF_RESUMING,     // alerte avant la reprise
    WF_SUSPENDED,    // geste à la console
    WF_DONE,
} wf_state_t;

typedef struct {
    uint16_t open_cs;     // vitesse « étape ouverte » / course libre
    uint16_t hr_min_cs;   // bornes de la régulation FC
    uint16_t hr_max_cs;
    bool auto_rearm;      // démarrage par la montre : réarmement après chaque course
    bool no_learn;        // vitesse de départ apprise coupée (ni lecture ni enregistrement)
} wf_settings_t;

typedef struct {
    bool cmd_start, cmd_stop, cmd_pause, cmd_speed;
    uint16_t speed_cs;
    bool warning;
    uint32_t warning_left_ms;
    uint16_t warning_cs;
} wf_out_t;

typedef struct {
    wf_settings_t cfg;
    wf_state_t state;
    bool have_msg;
    ws_msg_t msg;
    uint32_t last_msg_ms;
    bool lost;
    bool need_timer_off;      // le chrono tournait déjà à l'armement
    bool paused_seen;         // en suspension : pause vue sur la montre
    bool free_run;
    uint32_t phase_start_ms;
    uint32_t last_tick_ms;
    uint32_t step_id;
    uint32_t step_elapsed_ms;
    float step_dist_start_m;
    uint16_t hold_cs;         // dernière consigne envoyée (pas seulement annoncée), gardée sans cible ; 0 avant le départ
    bool presend_hr;          // dernière hausse anticipée : vers une étape FC…
    uint16_t presend_from_cs; // …et vitesse d'avant
    bool hr_step;
    pacer_t pacer;
    hrreg_t hr;
    uint16_t current_cs;
    uint16_t hr_sent_cs, hr_back_cs;   // dernière consigne si c'est une hausse due à la FC (0 sinon), et vitesse d'avant
    uint32_t msgs;
    hrlearn_t learn;          // mesures FC / vitesse (profil de la montre active)
    hrsteady_t steady;        // mesure à allure stable (étapes sans cible FC)
    uint32_t flat_ms;         // tapis à plat depuis (bande en marche)
    bool hr_seen;             // FC reçue au moins une fois…
    uint32_t last_hr_ms;      // …et quand, pour toute étape
    bool lrn_wait;            // vitesse apprise pas encore atteinte : sans FC récente, la bande garde sa vitesse
    uint32_t run_end_ms;      // dernier instant de marche suivie (pause et suspension ne comptent pas)
    bool retargeted;          // cible changée sans changement d'index…
    uint32_t retarget_ms;     // …à cet instant
    uint16_t start_warn_cs;   // vitesse annoncée par l'alerte de départ ou de reprise
    int16_t incline_dp;       // inclinaison lue sur le tapis, 0,1 %
    bool learn_dirty;         // une vitesse vient d'être retenue : à garder dans le profil
    uint8_t learned_bpm;      // dernière vitesse retenue (journal)
    uint16_t learned_cs;
    uint8_t lrn_bpm;          // étape FC en cours partie d'une vitesse apprise (page) : FC visée…
    uint16_t lrn_cs;          // …et vitesse de départ ; 0 sinon
    bool capped;              // vitesse voulue par la FC bloquée par la limite : rien n'est appris de cette étape
    uint32_t hr_run_ms;       // étape FC en cours : temps de marche suivie (reprises comprises)
    uint32_t mid_bpm, mid_cs; // sommes des périodes entre la 10e et la 20e minute (étape longue)…
    uint8_t mid_n;            // …et leur nombre
    bool tm_missing;          // tapis pas connecté (ou pas prêt) : aucun départ ni reprise
    bool no_tm;               // départ ou reprise refusé faute de tapis : chrono à arrêter puis relancer
} watchfollow_t;

void wf_init(watchfollow_t *w, const wf_settings_t *cfg);
void wf_set_settings(watchfollow_t *w, const wf_settings_t *cfg);
// Vitesses apprises du profil actif (NULL : aucune). Remet learn_dirty à false.
void wf_set_learn(watchfollow_t *w, const hrlearn_t *l);
// Montre identifiée en cours de route : régulation et mesures recommencent avec son profil.
// Après wf_set_settings et wf_set_learn.
void wf_forget_measures(watchfollow_t *w, uint32_t now);
// Dernière consigne pas partie vers le tapis (annulée) : la vitesse du moment redevient cs.
void wf_set_sent(watchfollow_t *w, uint16_t cs);
// Consigne ramenée à la limite au moment de l'envoi : si la limite remonte, la hausse sera à nouveau annoncée.
void wf_set_capped(watchfollow_t *w, uint16_t cs);
// Montre changée pendant que cs attendait : pas plus que belt_cs (dernière consigne partie ou vitesse du tapis), ou
// que la vitesse minimale si la bande vient seulement de recevoir l'ordre de départ (belt_cs = 0).
uint16_t wf_check_switch(const watchfollow_t *w, uint16_t cs, uint16_t belt_cs, uint16_t min_cs);
// Juste avant l'envoi au tapis : cs, ou la vitesse d'avant si cs est une hausse décidée avec une FC qui n'est plus
// récente (la commande a attendu dans la file).
uint16_t wf_check_hr(const watchfollow_t *w, uint16_t cs, uint32_t now);
// Une autre montre prend la suite : étape, anticipation et FC de la précédente oubliées. La bande garde sa
// vitesse jusqu'à la 1re étape de la nouvelle ; un chrono qui tourne déjà ne fait ni partir ni repartir la bande.
void wf_change_watch(watchfollow_t *w);
void wf_set_incline(watchfollow_t *w, int16_t incline_dp);
// Tapis prêt ou non. Sans tapis, un chrono lancé (ou relancé) ne fait ni décompte ni départ : no_tm, et il faudra
// voir le chrono arrêté (avant ou après le retour du tapis) puis relancé, tapis prêt. Un décompte en cours est annulé.
void wf_set_tm(watchfollow_t *w, bool ready);
void wf_arm(watchfollow_t *w, uint32_t now);
void wf_disarm(watchfollow_t *w);
void wf_on_msg(watchfollow_t *w, const ws_msg_t *m, float belt_dist_m, uint32_t now, wf_out_t *out);
void wf_on_console(watchfollow_t *w, safety_event_t ev, uint16_t belt_reported_cs, uint32_t now);
// Bouton Reprendre ; false : refusé, tapis pas prêt.
bool wf_resume_user(watchfollow_t *w, uint32_t now);
void wf_on_hr(watchfollow_t *w, uint8_t bpm, uint32_t now);
void wf_tick(watchfollow_t *w, const safety_t *s, float belt_dist_m, uint16_t belt_speed_cs,
             uint32_t now, wf_out_t *out);
// Liaison tapis perdue : suspension.
void wf_on_link_lost(watchfollow_t *w, uint32_t now);
bool wf_controls_belt(const watchfollow_t *w);
const char *wf_state_name(wf_state_t s);

#ifdef __cplusplus
}
#endif
