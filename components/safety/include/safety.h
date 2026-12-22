// Règles de sécurité : limites de vitesse, reconnaissance de l'écho du T900D,
// suspension sur geste à la console. Sans dépendance Bluetooth.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SAFETY_DEFAULT_LIMIT_CS 600   // 6 km/h
#define SAFETY_WARN_DELTA_CS    50    // hausse >= 0,5 km/h : alerte obligatoire
#define SAFETY_WARN_MS          5000  // durée de l'alerte
#define SAFETY_ECHO_MS          3000  // fenêtre de reconnaissance d'un écho
#define SAFETY_STOP_ECHO_MS     8000  // écho de notre Stop : le T900D l'a renvoyé 4,9 s après (2026-12-16)
#define SAFETY_ECHO_TOL_CS      10
#define SAFETY_RESTART_MS       10000 // relance à la console : retour du tapis à sa vitesse d'avant l'arrêt

typedef enum {
    SUSP_NONE = 0,
    SUSP_BOOT,            // démarrage : rien n'est armé
    SUSP_USER_STOP,       // STOP page / bouton / console série
    SUSP_CONSOLE_SPEED,   // + / - à la console
    SUSP_CONSOLE_STOP,    // stop/pause à la console
    SUSP_SAFETY_KEY,
    SUSP_CONTROL_LOST,
    SUSP_LINK_LOST,       // liaison tapis perdue
    SUSP_CMD_NOT_APPLIED, // consigne non appliquée par le tapis malgré les renvois
} safety_reason_t;

typedef enum {
    SEV_IGNORED = 0,
    SEV_ECHO,             // écho d'une de nos commandes
    SEV_CONSOLE_SPEED,
    SEV_CONSOLE_STOP,
    SEV_CONSOLE_PAUSE,
    SEV_CONSOLE_START,
    SEV_SAFETY_KEY,
    SEV_CONTROL_LOST,
} safety_event_t;

typedef struct {
    uint16_t user_limit_cs;
    bool range_known;
    uint16_t min_cs, max_cs, step_cs;
    bool suspended;
    safety_reason_t reason;
    struct { uint16_t cs; uint32_t until; bool used; } speed_echo[4];
    uint32_t start_echo_until;
    uint32_t stop_echo_until;
    bool start_echo_armed, stop_echo_armed;
} safety_t;

void safety_init(safety_t *s, uint16_t user_limit_cs);
void safety_set_range(safety_t *s, uint16_t min_cs, uint16_t max_cs, uint16_t step_cs);
void safety_forget_range(safety_t *s);
void safety_set_user_limit(safety_t *s, uint16_t cs);
uint16_t safety_effective_max(const safety_t *s);

// Ramène une consigne dans [min, limite effective], arrondie au pas du tapis.
// Retourne 0 si la consigne demandée est 0.
uint16_t safety_clamp_speed(const safety_t *s, uint16_t req_cs);

static inline bool safety_requires_warning(uint16_t from_cs, uint16_t to_cs)
{
    return to_cs >= from_cs + SAFETY_WARN_DELTA_CS;
}

// À appeler à chaque commande envoyée, pour reconnaître son écho.
void safety_note_sent_speed(safety_t *s, uint16_t cs, uint32_t now);
void safety_note_sent_start(safety_t *s, uint32_t now);
void safety_note_sent_stop(safety_t *s, uint32_t now);

// Classe un Fitness Machine Status. Suspend la commande sur geste à la console
// (vitesse, arrêt, pause, clé, contrôle perdu). Un démarrage console ne suspend pas.
safety_event_t safety_on_status(safety_t *s, uint8_t op, bool has_value, int32_t value, uint32_t now);

// Relance à la console : le T900D reprend de lui-même la vitesse d'avant l'arrêt (cs) et l'annonce comme
// une consigne. Ce n'est pas un geste sur « + » / « − » (attendu une fois, SAFETY_RESTART_MS au plus).
void safety_note_restart(safety_t *s, uint16_t cs, uint32_t now);

void safety_suspend(safety_t *s, safety_reason_t r);
void safety_resume(safety_t *s);
const char *safety_reason_name(safety_reason_t r);

// ---- Bande arrêtée à la console ou par la clé, puis relancée ----
// La relance se voit au Status 0x04 ou, à défaut, à la vitesse rapportée qui quitte 0.
typedef struct {
    bool stopped, zero;
    uint16_t run_cs;    // dernière vitesse rapportée bande en marche
    uint16_t stop_cs;   // la même au moment de l'arrêt
} beltstop_t;

void bs_on_stop(beltstop_t *b, uint16_t reported_cs);
// À chaque vitesse rapportée ; true une seule fois, quand la bande repart après un arrêt.
bool bs_on_speed(beltstop_t *b, uint16_t reported_cs);
// Notre propre départ, STOP, liaison perdue ou relance déjà traitée : plus rien à attendre.
static inline void bs_clear(beltstop_t *b) { b->stopped = false; }

// ---- Vérification qu'une consigne de vitesse a été appliquée par le tapis ----
// Une consigne envoyée doit être rapportée par le tapis (Treadmill Data) dans CC_DELAY_MS.
// Sinon elle est renvoyée (au plus CC_RETRIES fois), puis la commande est suspendue.
#define CC_DELAY_MS 3000
#define CC_RETRIES  2
#define CC_TOL_CS   5

typedef struct {
    bool on;
    uint16_t cs;
    uint32_t sent_ms;
    uint8_t retries;
} cmdcheck_t;

typedef enum { CC_NONE = 0, CC_APPLIED, CC_RESEND, CC_FAIL } cc_action_t;

// Appelée à chaque envoi effectif d'une consigne (un renvoi de la même valeur garde le compteur).
void cc_on_sent_speed(cmdcheck_t *c, uint16_t cs, uint32_t now);
static inline void cc_cancel(cmdcheck_t *c) { c->on = false; }
// reported_cs : vitesse rapportée par le tapis ; fresh : données du tapis récentes.
cc_action_t cc_check(cmdcheck_t *c, uint16_t reported_cs, bool fresh, uint32_t now);

// ---- Arrêt ou pause demandé : renvoyé tant que le tapis ne l'a pas confirmé ----
// Confirmé par la réponse du tapis ou un Status d'arrêt ; abandonné dès qu'un départ est demandé (boîtier ou
// console), et au plus tard SC_GIVE_UP_MS après la demande. « + », « − » ou un contrôle perdu n'y changent rien.
#define SC_DELAY_MS   3500
#define SC_RETRIES    3
#define SC_GIVE_UP_MS 20000

typedef struct {
    bool on;
    uint8_t kind;            // paramètre de la commande : 1 arrêt, 2 pause
    uint8_t tries;
    uint32_t asked_ms, last_ms;
} stopcheck_t;

typedef enum { SC_NONE = 0, SC_RESEND, SC_FAIL } sc_action_t;

void sc_ask(stopcheck_t *c, uint8_t kind, uint32_t now);
void sc_on_sent(stopcheck_t *c, uint32_t now);
// Tapis de nouveau prêt, file vidée : un arrêt encore attendu part tout de suite.
void sc_hurry(stopcheck_t *c, uint32_t now);
static inline void sc_done(stopcheck_t *c) { c->on = false; }
// Geste à la console alors que l'arrêt attend encore dans la file : true, il est abandonné et ne doit plus partir.
// Un arrêt demandé depuis moins de SC_DELAY_MS reste : le Status d'un départ arrive parfois après le STOP qui l'a suivi.
bool sc_console(stopcheck_t *c, uint32_t now);
// queued : la commande attend encore dans la file, inutile de l'y remettre.
sc_action_t sc_check(stopcheck_t *c, bool queued, uint32_t now);

#ifdef __cplusplus
}
#endif
