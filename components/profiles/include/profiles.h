// Profils par montre (2026-12-17) : chaque montre identifiée par le champ « Etape tapis »
// (identifiant salé « m-… », jamais l'empreinte elle-même) a ses réglages du suivi : nom, limite
// personnelle (jamais au-dessus de celle du boîtier), vitesse « étape ouverte », bornes FC et
// vitesses de départ apprises. Une montre inconnue reçoit un profil créé avec les réglages du
// boîtier ; plein, le profil le moins récemment utilisé laisse sa place.
// Partie pure (tests PC) : la carte principale garde la table en NVS et l'applique.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "hrreg.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PROF_MAX      4
#define PROF_ID_LEN   19      // « m- » + 16 hexa + 0 (même format que w_id)
#define PROF_NAME_MAX 24      // octets UTF-8, 0 final non compris
#define PROF_VERSION  1       // format de la table en flash

typedef struct {
    char id[PROF_ID_LEN];
    char name[PROF_NAME_MAX + 1];
    uint16_t limit_cs;               // limite personnelle, 0 : celle du boîtier
    uint16_t open_cs;                // vitesse « étape ouverte » / course libre
    uint16_t hr_min_cs, hr_max_cs;   // bornes de la régulation FC
    hrlearn_t learn;                 // vitesses de départ apprises
    uint32_t used;                   // horloge logique du dernier usage
} profile_t;

typedef struct {
    uint8_t version;
    uint8_t n;
    uint32_t clock;
    profile_t p[PROF_MAX];
} profiles_t;

typedef struct {
    uint16_t open_cs, hr_min_cs, hr_max_cs;   // réglages du boîtier, valeurs d'un nouveau profil
} prof_defaults_t;

void prof_init(profiles_t *t);
// Table relue de la flash : cohérente ? (sinon la carte repart d'une table vide)
bool prof_valid(const profiles_t *t);
int prof_find(const profiles_t *t, const char *id);   // -1 si absent
// Profil de la montre id (trouvé ou créé) ; il devient le plus récemment utilisé.
// *created : nouveau profil ; evicted (si non NULL, PROF_NAME_MAX + 1 octets) : nom du profil
// retiré pour lui faire de la place, vide sinon. -1 si id n'est pas un identifiant de montre.
int prof_use(profiles_t *t, const char *id, const char *name, const prof_defaults_t *d, bool *created,
             char *evicted);
bool prof_remove(profiles_t *t, int i);
// Valeurs modifiées depuis la page : false (rien changé) si l'une est hors limites.
bool prof_set_values(profile_t *p, uint16_t limit_cs, uint16_t open_cs, uint16_t hr_min_cs, uint16_t hr_max_cs);
// Nom : copié sans guillemets, barres obliques inverses, chevrons, & ni caractères de contrôle,
// coupé à PROF_NAME_MAX octets sans couper un caractère UTF-8. false s'il reste vide.
bool prof_set_name(profile_t *p, const char *name);
// Limite effective : celle du boîtier, abaissée par la limite personnelle du profil.
uint16_t prof_limit(uint16_t box_limit_cs, const profile_t *p);
bool prof_is_watch_id(const char *id);

// ---------- montre suivie « Automatique » (2026-12-17) ----------
// Le relais n'accepte qu'un champ à la fois. Suivi armé et bande arrêtée, le champ connecté est
// libéré (refusé 60 s par le relais) pour laisser la place à une autre montre quand, après
// PROF_AUTO_LOOK_MS de connexion sans départ :
//  - son signal moyen est sous PROF_AUTO_FAR_DBM (montre loin de la console) ;
//  - ou son chrono tournait déjà avant l'armement (activité d'une autre personne) et son signal
//    n'est pas celui d'une montre au poignet sur le tapis (sous PROF_AUTO_NEAR_DBM).
// Une fois par connexion ; jamais pendant que la bande suit la montre.
#define PROF_AUTO_LOOK_MS  10000
#define PROF_AUTO_FAR_DBM  (-75)
#define PROF_AUTO_NEAR_DBM (-65)

typedef struct {
    bool armed;            // suivi armé, bande pas encore partie
    bool field;            // champ connecté au relais
    uint8_t seq;           // n° de sa connexion
    int8_t rssi;           // dBm, 0 : inconnu
    bool stale_timer;      // son chrono tournait déjà à l'armement
    uint32_t now;
} prof_auto_in_t;

typedef struct {
    uint8_t seq;
    bool on;
    bool done;             // décision prise pour cette connexion
    uint32_t since;
    int32_t sum;
    uint16_t n;
} prof_auto_t;

// true : libérer maintenant le champ connecté. *avg : signal moyen retenu (journal).
bool prof_auto_tick(prof_auto_t *a, const prof_auto_in_t *in, int *avg);

#ifdef __cplusplus
}
#endif
