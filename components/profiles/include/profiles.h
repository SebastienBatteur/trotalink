// Profils par montre (2026-12-17) : chaque montre identifiée par le champ « Etape tapis »
// (identifiant salé « m-… », jamais l'empreinte elle-même) a ses réglages du suivi : nom, limite
// personnelle (jamais au-dessus de celle du boîtier), vitesse « étape ouverte », bornes FC et
// vitesses de départ apprises. Une montre inconnue reçoit un profil créé avec les réglages du
// boîtier ; plein, le profil le moins récemment utilisé laisse sa place.
// Partie pure (tests PC) : la carte principale garde la table en NVS et l'applique.
#pragma once
#include <stdbool.h>
#include <stddef.h>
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
    char id[PROF_ID_LEN];
    char name[PROF_NAME_MAX + 1];
    uint16_t limit_cs, open_cs, hr_min_cs, hr_max_cs;
    struct {
        uint8_t n;
        uint8_t bpm[6];
        uint16_t cs[6];
        uint8_t ok[6];
    } learn;
    uint32_t used;
} profile_v2_t;

typedef struct {
    uint8_t version;
    uint8_t n;
    uint32_t clock;
    profile_v2_t p[PROF_MAX];
} profiles_v2_t;

typedef struct {
    uint16_t open_cs, hr_min_cs, hr_max_cs;   // réglages du boîtier, valeurs d'un nouveau profil
} prof_defaults_t;

void prof_init(profiles_t *t);
// Table écrite par la v0.1.9-35 (format 2, avec un compteur par vitesse apprise) : reprise sans lui.
// false si ce n'est pas une table de ce format.
bool prof_from_v2(profiles_t *t, const void *blob, size_t n);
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
// Vitesse reçue de la page (centièmes de km/h) : 1 à 5 chiffres, 65535 au plus ; vide = 0. Une valeur plus
// longue est refusée : coupée par un tampon trop court, elle pourrait devenir 0 (« limite du boîtier »).
bool prof_parse_cs(const char *s, uint16_t *cs);
// Valeur d'un champ « a=1&b=x » (encodé comme un formulaire), décodée et coupée à n - 1 octets. Un octet nul
// (« %00 », ou % suivi d'autre chose que de l'hexa) devient 0x01 : refusé partout, il ne peut pas raccourcir
// une valeur en silence.
bool prof_form_get(const char *body, const char *key, char *out, size_t n);
// id figure-t-il dans la liste « m-…,m-… » ?
bool prof_listed(const char *ids, const char *id);

#ifdef __cplusplus
}
#endif
