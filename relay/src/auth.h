// Code d'accès de la page : protège ce qui fait bouger la bande, les réglages, le Wi-Fi et les
// mises à jour. Saisi une fois par appareil : la page garde ensuite l'identifiant de l'appareil et
// sa clé de session (localStorage), et signe chaque commande (components/pageauth). Lecture de
// l'état et STOP restent toujours libres.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define AUTH_DEV_HEX 16
#define AUTH_MAX_DEV 6

// Le code ne passe jamais sur le réseau : défi-réponse, voir components/pageauth/include/pageauth.h.
bool auth_has_code(void);
// Nouveau défi (GET /api/challenge), à usage unique, valable 2 min :
// {"code":0|1,"iter":2000,"nonce":"…","nsalt":"…"[,"salt":"…"]} ; retourne la longueur.
size_t auth_challenge_json(char *out, size_t n);
// Connexion : resp = HMAC(H, "TLLOGIN1" ‖ nonce), en hexadécimal ; name = nom de l'appareil (affiché).
// 0 : OK (identifiant du nouvel appareil dans dev) ; -1 : refusé ; -2 : trop d'essais (*wait_s) ;
// -3 : défi inconnu ou périmé (pas compté comme un essai).
int auth_login(const char *nonce, const char *resp, const char *name, char dev[AUTH_DEV_HEX + 1], uint32_t *wait_s);
// Change (ou crée) le code : clé H' (calculée par la page avec le sel neuf du défi) en clair
// dans hn s'il n'y a pas encore de code, sinon chiffrée par l'ancienne (enc, mac). Oublie tous
// les appareils et en crée un. Retourne NULL si OK, sinon le motif du refus.
const char *auth_set_code(const char *nonce, const char *hn, const char *enc, const char *mac, const char *name,
                          char dev[AUTH_DEV_HEX + 1]);

// Requête signée (en-têtes X-Dev, X-Ctr, X-Body, X-Mac). 0 : OK ; -1 : appareil inconnu ou
// signature fausse ; -2 : compteur déjà vu (*last = dernier accepté : la page repart au-dessus).
// Après un OK, auth_req_decrypt déchiffre les champs secrets de cette requête.
int auth_check(const char *method, const char *uri, const char *dev, const char *ctr, const char *body_hex,
               const char *mac, uint64_t *last);
// Début de chaque requête : oublie la clé de la précédente.
void auth_req_reset(void);
// Champ chiffré (hexadécimal) de la requête acceptée par le dernier auth_check ; false si invalide.
bool auth_req_decrypt(const char *field, const char *hex, char *out, size_t n);
// Appareil connu (pour l'affichage « cet appareil est autorisé » ; l'identifiant n'est pas secret).
bool auth_device_known(const char *dev);
// [{"id":"…","name":"…","last":ms,"me":0|1},…]
size_t auth_devices_json(char *out, size_t n, const char *me);
// Oublie un appareil ; false s'il est inconnu.
bool auth_forget(const char *dev);
// Console série (accès physique) : efface le code et tous les appareils.
void auth_reset(void);
// Sauvegarde / restauration de la configuration (web.c) : sel et clé H du code, en hexadécimal.
bool auth_export(char salt_hex[33], char hash_hex[65]);
bool auth_restore(const char *salt_hex, const char *hash_hex);
// Champ secret d'une réponse, chiffré pour l'appareil de la requête signée en cours ; son compteur.
bool auth_req_encrypt(const char *field, const char *plain, char *out, size_t n);
const char *auth_req_ctr(void);
