// État partagé de la carte principale. Toujours accédé sous app_lock().
// Les tâches : hôte NimBLE, contrôle (100 ms), liaison relais (uartlink), console.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "course.h"
#include "essai.h"
#include "footpod.h"
#include "profiles.h"
#include "ftms.h"
#include "safety.h"
#include "watchfollow.h"
#include "watchstep.h"
#include "workout.h"

#define FW_VERSION 0x0100   // 1.0

typedef enum { MODE_IDLE = 0, MODE_MANUAL, MODE_WORKOUT, MODE_WATCH, MODE_ESSAI } app_mode_t;

// Device Information (0x180A) du tapis : fabricant, modèle, firmware, matériel, numéro de série.
// Le numéro de série ne sert qu'à l'identifiant (jamais publié).
enum { DIS_MAKER = 0, DIS_MODEL, DIS_FW, DIS_HW, DIS_SERIAL, DIS_N };

typedef struct {
    uint16_t user_limit_cs;   // limite de vitesse utilisateur
    bool watch_start;         // démarrage par la montre (armement automatique)
    uint16_t open_cs;         // vitesse « étape ouverte » / course libre
    uint16_t hr_min_cs, hr_max_cs;  // bornes FC du suivi montre
    bool learn;               // vitesse de départ apprise (profils), activée par défaut
} settings_t;

typedef struct {
    // tapis
    bool tm_connected, tm_ready;
    int8_t tm_rssi, tm_rssi_min;   // signal de la liaison avec le tapis (dBm, 0 = pas encore mesuré)
    bool range_known;
    ftms_speed_range_t range;
    uint16_t tm_speed_cs;          // consigne rapportée par le tapis
    uint32_t tm_last_data_ms;
    uint32_t tm_distance_m;
    int16_t tm_incline_dp;
    bool incline_ok;               // consigne d'inclinaison possible (plage lue ou fonction annoncée)
    bool irange_known;
    ftms_incline_range_t irange;
    course_t course;               // parcours : inclinaison d'après un GPX
    uint32_t tm_rejected;
    bool feat_known;
    ftms_feature_t feat;
    bool tm_addr_known;
    uint8_t tm_addr[6];            // adresse Bluetooth du tapis (jamais publiée)
    char dis[DIS_N][49];
    bool dis_done;
    char tm_id[19];                // identifiant de machine salé (§ 5.1 de la spécification d'essai)
    // footpod / montre
    footpod_model_t fp;
    bool watch_connected;
    uint16_t watch_conn;
    bool watch_encrypted;
    bool watch_subscribed;         // montre abonnée aux mesures RSC
    bool w_addr_ok;                // adresse d'identité de la montre publique ou statique (jamais publiée)
    uint8_t w_addr[6];
    bool w_ident_ok;               // message d'identification reçu du champ (par le relais)
    ws_ident_t w_ident;            // empreinte de la montre (jamais publiée telle quelle)
    char w_id[19];                 // identifiant salé de la montre, vide si aucun
    uint8_t w_id_src;              // 0 aucun, 1 champ de données, 2 adresse Bluetooth
    // profils par montre (identifiant du champ, w_id_src 1)
    profiles_t profiles;
    int8_t prof_active;            // profil appliqué, -1 : réglages du boîtier
    char prof_lock[PROF_ID_LEN];   // montre suivie imposée par la page, vide : la première connectée
    bool watch_switched;           // autre montre : une hausse de la précédente peut encore être dans la file
    bool w_foreign;                // le champ connecté n'est pas celui de la montre suivie
    uint16_t prof_rev;             // change à chaque modification (renvoi au relais)
    uint8_t relay_conn_seq;        // n° de connexion du champ au relais (HELLO), 0 : inconnu
    // FC
    uint8_t hr_bpm;
    uint32_t hr_last_ms;
    bool hr_subscribed;
    // relais
    bool relay_present;
    uint32_t relay_last_ms;
    uint16_t relay_version;
    uint8_t relay_ble;
    uint16_t relay_rx;
    uint32_t step_msgs;
    uint32_t step_last_ms;
    // logique
    app_mode_t mode;
    safety_t safety;
    runner_t runner;
    watchfollow_t wf;
    essai_t essai;                 // assistant « Essai du matériel »
    bool warning;
    uint32_t warning_left_ms;
    uint16_t warning_cs;
    uint16_t last_cmd_cs;          // dernière consigne envoyée par nous
    beltstop_t beltstop;           // arrêt à la console ou clé retirée, puis relance
    cmdcheck_t cmdcheck;           // la dernière consigne a-t-elle été appliquée ?
    settings_t settings;
    bool ota_busy;
    bool upd;                      // mise à jour : Bluetooth coupé, aucun changement accepté (control_update_*)
    uint32_t upd_t0, upd_seen_ms;
    char last_event[96];
    uint32_t event_seq;
} app_t;

extern app_t g_app;

void app_lock(void);
void app_unlock(void);
uint32_t app_now_ms(void);
// Journal : série + dernier événement affiché sur la page. À appeler sous verrou ou non.
void app_event(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void app_event_long(const char *title, const char *text);   // motif d'un échec, en entier
size_t app_log_json(char *out, size_t n);   // 40 derniers événements, pour la page

// settings.c
void settings_load(settings_t *s);
void settings_save(const settings_t *s);
// Profils par montre et montre suivie, en NVS (espace « prof »).
void profiles_load(profiles_t *t, char lock[PROF_ID_LEN]);
bool profiles_save(const profiles_t *t, const char *lock);

// Sel du boîtier (16 octets, tiré au premier démarrage, gardé en NVS, jamais publié).
void ident_salt(uint8_t salt[16]);
bool ident_set_salt(const uint8_t salt[16]);

// Parcours en NVS (profil, réglages) : relu au démarrage.
void course_store_load(course_t *c);
void course_store_save_profile(const crs_profile_t *p);   // p NULL : effacé
void course_store_save_params(const crs_params_t *par);

// Historique pour les graphiques : un point toutes les 2 s, gardé par le relais (remote.c).
typedef struct {
    uint32_t t_s;
    uint16_t belt_cs, target_cs;
    uint8_t hr;
    uint8_t hr_lo, hr_hi;   // fourchette de FC de l'étape (0 : pas de cible FC ; égales : cible seule)
} hist_point_t;
void history_reset(void);
void history_add(const hist_point_t *p);
