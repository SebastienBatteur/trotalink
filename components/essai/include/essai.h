// SPDX-License-Identifier: AGPL-3.0-or-later
// Assistant « Essai du matériel » : moteur des parcours Tapis et Montre (spécification
// specs/scenario-essai-materiel.md, §§ 3, 4.1 et 4.2). Sans dépendance Bluetooth ni écran :
// la carte principale lui donne les mesures et applique ses commandes ; le relais affiche les
// consignes (le moteur ne donne que des identifiants et des valeurs).
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "safety.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ES_CAP_CS        400     // vitesse d'essai plafonnée à 4 km/h (§ 3.2)
#define ES_RUN_CS        200     // vitesse de marche des étapes (2 km/h)
#define ES_INCL_MAX_DP   20      // inclinaison d'essai : au plus 2 %
#define ES_WARN_MS       SAFETY_WARN_MS   // alerte avant départ ou hausse (5 s)
#define ES_EVENT_MS      15000   // A→Q : question si rien n'est capté en 15 s
#define ES_NOANSWER_MS   60000   // question sans réponse, bande en marche : arrêt
#define ES_PAGE_MS       15000   // page muette, bande en marche : arrêt
#define ES_CMD_MS        3000    // réponse du Control Point attendue
#define ES_ECHO_MS       3000    // écho d'une consigne en Status
#define ES_STOPPED_MS    15000   // la bande doit s'arrêter dans ce délai
#define ES_MOVING_MS     20000   // la bande doit partir dans ce délai (T900D après reconnexion : ~9 s)
#define ES_INCL_SETTLE_MS 5000   // T13 : bande stabilisée avant la consigne d'inclinaison (écho 0x06 manqué si envoyée 1 s après le départ)
#define ES_DISC_MS       5000    // T12 : la liaison doit tomber dans ce délai
#define ES_RECO_MS       60000   // T12 : reconnexion attendue
#define ES_LU_LEN        12      // valeur lue saisie (texte court)
#define ES_W_WAIT_MS     30000   // montre : liaison footpod ou FC attendues 30 s
#define ES_W_DIST_MS     120000  // M6 : 2 min à la vitesse d'essai avant la question de distance
#define ES_W_DIST_SHOW_MS 3000   // M6 : la montre affiche la distance 1 à 2 s après le footpod (essai du 2026-12-16)
#define ES_W_PAUSE_MS    10000   // M7 : la montre se met en pause dans les 10 s
#define ES_W_FIELD_MS    12000   // M8 : le champ écrit au moins toutes les 5 s (et l'identification toutes les 10 s)

// Parcours (lançables séparément ou ensemble, § 4).
enum { ES_C_TAPIS = 1, ES_C_MONTRE = 2 };

// Tests, dans l'ordre de docs/essais/schema.json (x-repartition « tapis » puis « montre »).
// ES_T_API (repris de la liste du SDK d'après le numéro de pièce) et ES_T_FOLLOW (M10, facultatif)
// ne sont pas mesurés par le moteur : jamais notés.
typedef enum {
    ES_T_SVC = 0, ES_T_FEATURE, ES_T_RANGE, ES_T_SPEED, ES_T_HR, ES_T_CTRL, ES_T_START, ES_T_SETSPD,
    ES_T_SETSPD_CONSOLE, ES_T_STOP, ES_T_STOP_PAGE, ES_T_PAUSE, ES_T_STUSER, ES_T_STKEY, ES_T_STSTART,
    ES_T_STSPEED, ES_T_STLOST, ES_T_INCFEAT, ES_T_INCRANGE, ES_T_SETINC, ES_T_STINCL, ES_T_RECO, ES_T_USB,
    ES_T_FOOTPOD, ES_T_HRBCAST, ES_T_API, ES_T_FIELD, ES_T_FOLLOW, ES_T_AUTOPAUSE, ES_T_ALLURE, ES_T_CADENCE,
    ES_T_DISTANCE,
    ES_NT
} es_test_t;
#define ES_NT_TAPIS ES_T_FOOTPOD   // tests du parcours Tapis : 0 .. ES_NT_TAPIS - 1
const char *es_test_name(es_test_t t);   // identifiant du rapport (« setspd-console »…)

// Étapes T1 à T17 (§ 4.1), préparation et M1 à M8 (§ 4.2), puis la fin. T1 (lecture) et T2
// (contrôle) servent aussi au parcours Montre seul (leurs résultats ne sont alors pas notés).
typedef enum {
    ES_S_READ = 0, ES_S_CTRL, ES_S_START, ES_S_SPEED_UP, ES_S_SPEED_DOWN, ES_S_PAUSE, ES_S_PLUS, ES_S_CSTOP,
    ES_S_CSTART, ES_S_STOP, ES_S_KEY, ES_S_RECO, ES_S_INCL, ES_S_PAGESTOP, ES_S_LOST, ES_S_HR, ES_S_USB,
    ES_S_W_PREP, ES_S_W_ID, ES_S_W_FOOTPOD, ES_S_W_HR, ES_S_W_PACE, ES_S_W_CADENCE, ES_S_W_DIST,
    ES_S_W_AUTOPAUSE, ES_S_W_FIELD,
    ES_S_END, ES_NS
} es_step_t;

typedef enum { ES_IDLE = 0, ES_RUN, ES_PAUSED, ES_DONE } es_state_t;
typedef enum { ES_END_NONE = 0, ES_END_COMPLET, ES_END_PARTIEL, ES_END_INTERROMPU } es_end_t;

// Pourquoi le scénario est en pause ou interrompu.
typedef enum {
    ES_R_NONE = 0,
    ES_R_NOANSWER,    // pause : question sans réponse 60 s, bande en marche
    ES_R_PAGE,        // pause : page muette 15 s, bande en marche
    ES_R_GESTURE,     // interrompu : geste à la console hors de l'étape qui le demande
    ES_R_CTRL_LOST,   // interrompu : contrôle perdu (Status 0xFF)
    ES_R_LINK,        // interrompu : liaison avec le tapis perdue
    ES_R_STOP,        // interrompu : STOP (page, BOOT, console série) hors de l'étape T14
    ES_R_ABORT,       // interrompu : abandon demandé
    ES_R_NOSTOP,      // interrompu : la bande ne s'arrête pas
    ES_R_NOSTART,     // interrompu : la bande ne part pas
} es_reason_t;

// Consigne ou question affichée par la page (le texte est sur le relais).
typedef enum {
    ES_P_NONE = 0,
    ES_P_AUTO,           // mesure en cours, rien à faire
    ES_P_WARN,           // alerte avant départ ou hausse (warn_cs)
    // questions oui / non / je ne sais pas
    ES_Q_BELT_MOVES = 10,   // T3 : la bande avance-t-elle lentement ?
    ES_Q_BELT_STOPPED,      // T6, T10, T14 : la bande s'est-elle arrêtée ?
    ES_Q_PLUS,              // T7 : rien capté ; as-tu appuyé sur + (la vitesse a changé) ?
    ES_Q_CSTOP,             // T8 : rien capté ; as-tu appuyé sur Stop (la bande s'est arrêtée) ?
    ES_Q_CSTART,            // T9 : rien capté ; as-tu appuyé sur Start (la bande est repartie) ?
    ES_Q_KEY,               // T11 : rien capté ; as-tu retiré la clé (la bande s'est arrêtée) ?
    ES_Q_USB,               // T17 : boîtier alimenté par le port USB de la console ?
    ES_Q_USB_LED,           // T17 : voyant rouge allumé après la mise en veille du tapis ?
    ES_Q_HRBCAST,           // M3 : rien reçu ; la diffusion de la FC est-elle activée ?
    ES_Q_AUTOPAUSE,         // M7 : l'activité s'est-elle mise en pause d'elle-même ?
    // lecture d'une valeur (oui exactement / proche / non + valeur lue)
    ES_Q_CONSOLE_SPEED = 30,   // T4, T5 : la console affiche att (0,01 km/h)
    ES_Q_CONSOLE_INCL,         // T13 : la console affiche att (0,1 %)
    ES_Q_W_PACE,               // M4 : la montre affiche l'allure de att (0,01 km/h)
    ES_Q_W_CADENCE,            // M5 : la montre affiche environ att pas/min
    ES_Q_W_DIST,               // M6 : le boîtier a compté att m ; distance de l'activité ?
    // bouton « C'est fait »
    ES_Q_KEY_BACK = 40,     // T11 : remets la clé
    ES_Q_W_READY,           // préparation de la montre faite (footpod, activité Tapis démarrée, FC)
    // consignes : un geste est attendu (pas de bouton, question après 15 s)
    ES_I_PLUS = 50,         // T7 : appuie une fois sur +
    ES_I_CSTOP,             // T8 : appuie sur Stop à la console
    ES_I_CSTART,            // T9 : appuie sur Start à la console
    ES_I_KEY,               // T11 : retire la clé
    ES_I_PAGESTOP,          // T14 : appuie sur le gros bouton STOP de la page
    ES_I_FOOTPOD,           // M2 : connecte la montre au capteur Foulée « Trotalink » (30 s)
    ES_I_HRBCAST,           // M3 : active la diffusion de la FC (30 s, puis question)
} es_prompt_t;

typedef enum { ES_K_NONE = 0, ES_K_YESNO, ES_K_VALUE, ES_K_DONE, ES_K_GESTURE } es_kind_t;
es_kind_t es_prompt_kind(es_prompt_t p);

// Réponses : oui/non/je ne sais pas ; lecture exacte / proche / fausse (avec la valeur lue).
enum { ES_A_YES = 1, ES_A_NO = 2, ES_A_DUNNO = 3 };
enum { ES_A_EXACT = 1, ES_A_CLOSE = 2, ES_A_WRONG = 3 };

typedef enum { ES_ST_NONE = 0, ES_ST_OK, ES_ST_KO, ES_ST_TBC, ES_ST_NT } es_status_t;   // NT : non testable par l'essai
typedef enum { ES_SRC_NONE = 0, ES_SRC_MESURE, ES_SRC_USER, ES_SRC_NONFAIT } es_source_t;

// Détail d'un résultat (texte sur le relais), avec v1 / v2.
typedef enum {
    ES_W_NONE = 0,
    ES_W_READ,          // lu : v1, v2 selon le test (Feature / cibles, min / max…)
    ES_W_NOTREAD,       // pas lu
    ES_W_NOTANNOUNCED,  // fonction non annoncée par Feature
    ES_W_RESP,          // réponse v1 en v2 ms
    ES_W_NORESP,        // pas de réponse en 3 s
    ES_W_ECHO,          // écho Status de notre consigne (v1 = valeur)
    ES_W_NOECHO,        // pas d'écho en Status
    ES_W_GESTURE,       // Status v1 reçu après le geste demandé
    ES_W_NOGESTURE,     // rien capté en 15 s, réponse de l'utilisateur
    ES_W_USER,          // réponse de l'utilisateur
    ES_W_REACHED,       // Treadmill Data : v1 (0,01 km/h), attendu v2
    ES_W_NOTREACHED,    // Treadmill Data : v1 au lieu de v2
    ES_W_RECO,          // reconnecté en v1 s, aucune consigne renvoyée
    ES_W_NORECO,        // pas de reconnexion en 60 s (v1 = 1 si la liaison n'est même pas tombée)
    ES_W_HR,            // FC v1 vue dans Treadmill Data
    ES_W_NOHR,          // pas de FC dans Treadmill Data (pas de capteur ?)
    ES_W_LOST,          // Status 0xFF reçu et traité
    ES_W_NOLOST,        // non testable : aucun événement n'a retiré le contrôle au boîtier
    ES_W_DEP,           // non testable : v1 = test dont il dépend (es_test_t)
    ES_W_SKIP,          // étape passée
    ES_W_NOTRUN,        // pas atteinte (essai interrompu ou abandonné)
    ES_W_NOUSB,         // pas alimenté par la console
    ES_W_FP,            // footpod connecté (v1 = 1 si abonné aux mesures)
    ES_W_NOFP,          // pas de liaison footpod en 30 s
    ES_W_WHR,           // FC v1 reçue de la montre sur la liaison footpod
    ES_W_NOWHR,         // pas de FC de la montre en 30 s (réponse v1)
    ES_W_FPZERO,        // footpod à 0 en v1 ms après l'arrêt de la bande ; réponse de l'utilisateur
    ES_W_NOFPZERO,      // footpod pas à 0 (v1 = vitesse envoyée, 0,01 km/h)
    ES_W_FIELD,         // champ de données : v1 étapes reçues pendant l'essai, v2 = 1 si identifié
    ES_W_NOFIELD,       // rien du champ de données (pas installé ou pas sur l'écran)
} es_why_t;

typedef struct {
    uint8_t st, src, why;
    int32_t v1, v2;
    int16_t att;              // valeur attendue (0,01 km/h ou 0,1 %), 0 sinon
    char lu[ES_LU_LEN];       // valeur lue saisie
} es_res_t;

// Ce que la carte principale sait du tapis, donné à chaque tick.
typedef struct {
    bool tm_ready;            // liaison prête (abonnements faits)
    bool moving;              // bande en marche (vitesse rapportée > 0, données récentes)
    uint16_t speed_cs;        // vitesse rapportée (Treadmill Data)
    uint16_t limit_cs;        // limite effective : min(limite utilisateur, max du tapis)
    bool range_known; uint16_t vmin_cs, vmax_cs, vstep_cs;
    bool feat_known; uint32_t feat_machine, feat_target;
    bool irange_known; int16_t imin_dp, imax_dp; uint16_t istep_dp;
    bool incline_ok;          // consigne d'inclinaison possible (plage lue ou Feature)
    // montre (parcours Montre)
    bool fp_conn, fp_sub;     // montre connectée au footpod, abonnée aux mesures
    bool w_hr;                // FC de la montre reçue il y a moins de 5 s
    uint8_t w_hr_bpm;
    uint32_t fp_dist_dm;      // distance envoyée par le footpod (0,1 m)
    uint16_t fp_speed_cs;     // vitesse envoyée par le footpod
    uint32_t steps;           // messages d'étape reçus du champ (compteur depuis le démarrage)
    bool w_ident;             // identification reçue du champ
} es_in_t;

typedef struct {
    bool cmd_ctrl, cmd_start, cmd_stop, cmd_pause, cmd_speed, cmd_incline, cmd_disconnect;
    uint16_t speed_cs;
    int16_t incline_dp;
    bool warning;
    uint32_t warning_left_ms;
    uint16_t warning_cs;
} es_out_t;

typedef struct {
    es_state_t state;
    es_end_t end;
    es_reason_t reason;
    es_step_t step;
    uint8_t sub;              // avancement dans l'étape
    uint32_t t0;              // début de la sous-étape
    uint32_t page_ms;         // dernier signe de vie de la page
    uint32_t user_ms;         // début de l'attente de l'utilisateur (consigne ou question)
    es_prompt_t prompt;
    int16_t att;
    bool warn_on;
    uint16_t warn_cs;
    uint32_t warn_until;
    bool moving;              // bande en marche au dernier tick
    bool start_due;           // départ envoyé, bande pas encore en marche
    bool skip_stop;           // étape passée depuis le dernier tick
    uint16_t from_cs;         // T4, T5 : vitesse au moment de la consigne
    uint32_t wait_ms;         // T4, T5 : durée de la rampe
    // commande en attente de réponse
    uint8_t wait_op;
    bool resp_got, resp_retry;
    uint8_t resp_code;
    uint32_t cmd_ms, resp_ms;
    // écho, geste, réponse de l'utilisateur
    bool echo; int32_t echo_val;
    bool gesture; uint8_t gesture_op;
    bool answered; uint8_t answer; char lu[ES_LU_LEN];
    bool page_stop;           // T14 : STOP de la page reçu
    bool link_down;           // T12 : liaison tombée
    // essai
    bool ctrl_ok, start_ok, spd_ok;
    bool hr_seen; uint8_t hr_bpm;
    bool lost_seen;
    bool skipped;
    uint16_t hi_cs, lo_cs;    // vitesses d'essai (T4 et marche)
    int16_t incl_dp, incl_min_dp;
    es_in_t info;             // ce qui a été lu en T1 (pour le rapport)
    // parcours Montre
    uint8_t courses;          // ES_C_TAPIS | ES_C_MONTRE
    uint32_t dist0_dm;        // distance du footpod quand la montre est prête (début de l'activité)
    uint32_t steps0;          // messages d'étape au début du parcours Montre
    uint32_t hi_ms;           // M4 : vitesse d'essai atteinte (début des 2 min de M6)
    uint32_t dist_m;          // M6 : distance comptée par le boîtier
    bool w_ident;             // M1 : identification reçue
    uint16_t rev;             // change à chaque modification des résultats ou de l'étape
    es_res_t res[ES_NT];
} essai_t;

// Conditions de départ (§ 3.1 et 3.8).
typedef struct {
    bool key, nobody, stop_reach, apps_closed;   // liste de départ cochée
    bool tm_ready, moving, session, follow, ota;
} es_start_ctx_t;
// NULL si l'assistant peut démarrer, sinon la raison (texte court, ASCII).
const char *es_check_start(const es_start_ctx_t *c);

void es_init(essai_t *e);
// courses : ES_C_TAPIS, ES_C_MONTRE ou les deux.
void es_start(essai_t *e, uint32_t now, uint8_t courses);
bool es_active(const essai_t *e);   // en cours ou en pause : séances, suivi et mises à jour refusés
void es_tick(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out);

// Événements (la carte principale les donne tels quels).
void es_on_page(essai_t *e, uint32_t now);   // signe de vie de la page
void es_on_cp(essai_t *e, uint8_t op, uint8_t result, uint32_t now);   // réponse du Control Point
// Status classé par safety_on_status ; retourne true s'il était attendu par l'étape.
bool es_on_status(essai_t *e, safety_event_t ev, uint8_t op, bool has_value, int32_t value, uint32_t now);
void es_on_link(essai_t *e, bool up, uint32_t now);
void es_on_tm_hr(essai_t *e, uint8_t bpm);
// STOP (page, BOOT, console série). Retourne true si l'essai continue (T14 attend le STOP de la page).
bool es_on_user_stop(essai_t *e, bool from_page, uint32_t now);

// Actions de la page. Retournent false si refusées (mauvaise question, réponse invalide…).
bool es_answer(essai_t *e, es_prompt_t p, uint8_t code, const char *lu, uint32_t now);
bool es_skip(essai_t *e, uint32_t now);
bool es_resume(essai_t *e, uint32_t now);    // après une pause (60 s sans réponse, page perdue)
void es_abort(essai_t *e, uint32_t now);

// Temps restant de l'attente en cours (alerte, geste, réponse), pour la page ; 0 si aucune.
uint32_t es_left_ms(const essai_t *e, uint32_t now);

const char *es_state_name(es_state_t s);
const char *es_end_name(es_end_t e);
const char *es_reason_name(es_reason_t r);
const char *es_status_name(es_status_t s);
const char *es_source_name(es_source_t s);

// Identifiant de machine (§ 5.1) : prefixe + 8 premiers octets de HMAC-SHA256(sel, donnée) en
// hexadécimal (« t-3fa9c1d2e4b5a697 »). out : au moins 19 octets.
void es_machine_id(const uint8_t salt[16], const uint8_t *data, size_t len, char prefix, char out[19]);

#ifdef __cplusplus
}
#endif
