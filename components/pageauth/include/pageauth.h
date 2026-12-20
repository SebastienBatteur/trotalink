// Code d'accès de la page : connexion par défi-réponse, le code ne passe jamais sur le réseau.
// Le même calcul est fait par la page (relay/src/web/tlauth.js) ; vecteur commun dans
// test/test_sha256 et tools/test_tlauth.html.
//
//   H      = dérivation(sel, code) : HMAC(sel, code), puis PA_ITER fois HMAC(sel, ·) ; seule H
//            est gardée par le relais (NVS), jamais le code.
//   défi   = nonce de 16 octets, à usage unique, donné par GET /api/challenge avec le sel.
//   connexion : réponse = HMAC(H, "TLLOGIN1" ‖ nonce).
//   changement de code : nouvelle H' calculée par la page avec un sel neuf donné par le défi,
//            envoyée chiffrée : enc = H' XOR HMAC(H, "TLNEW1" ‖ nonce),
//            mac = HMAC(H, "TLCHG1" ‖ nonce ‖ enc). Premier code (pas de H) : H' en clair, depuis
//            le point d'accès seulement, et une fois son mot de passe d'origine changé.
// Quelqu'un qui écoute un échange peut encore chercher un code court hors ligne (PA_ITER essais
// HMAC par candidat) : d'où les codes longs conseillés.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PA_ITER 2000
#define PA_SALT_LEN 16
#define PA_NONCE_LEN 16
#define PA_KEY_LEN 32

void pa_derive(const uint8_t salt[PA_SALT_LEN], const char *code, uint8_t out[PA_KEY_LEN]);
void pa_login_resp(const uint8_t h[PA_KEY_LEN], const uint8_t nonce[PA_NONCE_LEN], uint8_t out[PA_KEY_LEN]);
// Côté page (et tests) : chiffre la nouvelle clé pour le changement de code.
void pa_change_seal(const uint8_t h_old[PA_KEY_LEN], const uint8_t nonce[PA_NONCE_LEN],
                    const uint8_t h_new[PA_KEY_LEN], uint8_t enc[PA_KEY_LEN], uint8_t mac[PA_KEY_LEN]);
// Côté relais : vérifie le mac (temps constant) puis déchiffre. false : ancien code faux.
bool pa_change_open(const uint8_t h_old[PA_KEY_LEN], const uint8_t nonce[PA_NONCE_LEN],
                    const uint8_t enc[PA_KEY_LEN], const uint8_t mac[PA_KEY_LEN], uint8_t h_new[PA_KEY_LEN]);
// Hexadécimal exact (2n caractères, puis fin de chaîne) ; false sinon.
bool pa_from_hex(const char *s, uint8_t *out, int n);

// ---------- appareils et requêtes signées ----------
// À la connexion (ou au changement de code), le relais crée un appareil : identifiant de 8 octets
// (public) et clé de session K = HMAC(H, "TLDEV1" ‖ nonce ‖ id), calculée des deux côtés ; K ne
// passe jamais sur le réseau. Chaque commande porte ensuite :
//   X-Dev : id (hexadécimal), X-Ctr : compteur décimal strictement croissant par appareil
//   (millisecondes de l'horloge de l'appareil), X-Body : SHA-256 du corps (hexadécimal) ou « - »,
//   X-Mac : HMAC(K, "TLREQ1\n" méthode "\n" chemin?requête "\n" compteur "\n" X-Body) (hexadécimal).
// Une requête capturée ne peut être ni rejouée (compteur) ni modifiée (corps, chemin).
// Champs secrets d'une commande (mots de passe Wi-Fi, code montre) : chiffrés par pa_xor, flot
// HMAC(K, "TLENC1\n" compteur "\n" champ "\n" n° de bloc), propre à chaque requête.
#define PA_DEV_LEN 8
#define PA_MAX_URI 200
void pa_dev_key(const uint8_t h[PA_KEY_LEN], const uint8_t nonce[PA_NONCE_LEN], const uint8_t id[PA_DEV_LEN],
                uint8_t k[PA_KEY_LEN]);
// false si le chemin est trop long (> PA_MAX_URI).
bool pa_req_mac(const uint8_t k[PA_KEY_LEN], const char *method, const char *uri, const char *ctr,
                const char *body_hex, uint8_t mac[PA_KEY_LEN]);
// Chiffre ou déchiffre (même opération) n octets.
void pa_xor(const uint8_t k[PA_KEY_LEN], const char *ctr, const char *field, uint8_t *data, int n);
// En-tête « Host » acceptable : adresse IPv4 exacte, ou « trotalink » / « tapisbridge » (ancien nom) seul ou dans un
// domaine privé (.local, .lan, .home, .home.arpa, .internal, .localdomain), port compris. Un nom public qui
// commencerait pareil (« trotalink.exemple.com ») est refusé : il pourrait servir à un « DNS rebinding ».
bool pa_host_ok(const char *host);
// Langue préférée d'un en-tête « Accept-Language » parmi n codes de deux lettres : poids « q » le plus haut (1 par défaut),
// la première citée à égalité, jamais une langue à q=0. Rend son rang, ou -1 si aucune.
int pa_lang(const char *hdr, const char *const codes[], int n);
// Compteur décimal (1 à 19 chiffres, sans signe) ; false sinon.
bool pa_parse_ctr(const char *s, uint64_t *out);

#ifdef __cplusplus
}
#endif
