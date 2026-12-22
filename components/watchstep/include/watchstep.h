// Message « étape » envoyé par le champ de données Connect IQ (version 3, 20 octets :
// une écriture BLE simple sur la montre est limitée à 20 octets).
// Format : voir CLAUDE.md, section Messages.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WS_LEN 20
#define WS_MAGIC 0x54
#define WS_VERSION 3

// UUID du service « étape » (relais) : 7a1b0001-3c6e-4f8a-9d2b-5e4f6a7b8c9d
// et de sa caractéristique d'écriture : 7a1b0002-…
#define WS_SERVICE_UUID128 0x9d,0x8c,0x7b,0x6a,0x4f,0x5e,0x2b,0x9d,0x8a,0x4f,0x6e,0x3c,0x01,0x00,0x1b,0x7a
#define WS_CHAR_UUID128    0x9d,0x8c,0x7b,0x6a,0x4f,0x5e,0x2b,0x9d,0x8a,0x4f,0x6e,0x3c,0x02,0x00,0x1b,0x7a
// Authentification de la liaison (facultative, « code montre » choisi dans la page et saisi dans
// les paramètres du champ) : 7a1b0003-…. Lecture : défi de 8 octets, nouveau à chaque connexion.
// Écriture : les 8 premiers octets de HMAC-SHA256(code, "TLAUTH1" + défi). Une fois la réponse
// juste, la connexion est autorisée ; sans code défini sur le relais, tout est accepté.
#define WS_AUTH_UUID128    0x9d,0x8c,0x7b,0x6a,0x4f,0x5e,0x2b,0x9d,0x8a,0x4f,0x6e,0x3c,0x03,0x00,0x1b,0x7a
#define WS_NONCE_LEN 8
#define WS_TAG_LEN 8

typedef enum { WS_T_NONE = 0, WS_T_SPEED = 1, WS_T_HR = 2 } ws_target_t;
typedef enum { WS_D_OPEN = 0, WS_D_TIME = 1, WS_D_DISTANCE = 2 } ws_dur_t;
typedef enum { WS_TIMER_OFF = 0, WS_TIMER_STOPPED = 1, WS_TIMER_PAUSED = 2, WS_TIMER_ON = 3 } ws_timer_t;

typedef struct {
    uint8_t type;      // ws_target_t
    uint8_t dur_type;  // ws_dur_t
    uint16_t lo, hi;   // vitesse 0,01 km/h ou FC bpm
    uint16_t dur;      // s ou m
} ws_step_t;

typedef struct {
    uint8_t seq;
    bool workout_active;
    bool next_valid;
    uint8_t timer;     // ws_timer_t
    uint8_t index;
    ws_step_t cur, next;
} ws_msg_t;

uint8_t ws_crc8(const uint8_t *buf, size_t len);
bool ws_decode(const uint8_t *buf, size_t len, ws_msg_t *out);
void ws_encode(const ws_msg_t *m, uint8_t out[WS_LEN]);
// Consigne retenue pour une cible vitesse : milieu de la plage (ou la seule valeur donnée).
uint16_t ws_speed_mid(const ws_step_t *s);
uint8_t ws_hr_mid(const ws_step_t *s);
bool ws_timer_running(uint8_t timer);

// Réponse attendue au défi (voir WS_AUTH_UUID128).
void ws_auth_tag(const char *code, const uint8_t nonce[WS_NONCE_LEN], uint8_t tag[WS_TAG_LEN]);

// Message d'identification de la montre (spécification d'essai, § 5.2) : écrit une fois par
// connexion sur 7a1b0004-…, après l'authentification si un code montre est réglé. 20 octets :
// 'I', version 1, partie centrale du numéro de pièce (5 caractères ASCII, « 00000 » si inconnue),
// firmware u16 LE (majeur × 100 + mineur), 8 premiers octets de SHA-256(uniqueIdentifier) calculés
// sur la montre, 2 octets réservés (0), CRC-8 des octets 0 à 18.
#define WS_IDENT_UUID128   0x9d,0x8c,0x7b,0x6a,0x4f,0x5e,0x2b,0x9d,0x8a,0x4f,0x6e,0x3c,0x04,0x00,0x1b,0x7a
#define WS_IDENT_MAGIC 0x49
#define WS_IDENT_VERSION 1
#define WS_IDENT_HASH_LEN 8

typedef struct {
    char part[6];                       // « B4313 », chaîne vide si inconnue (« 00000 »)
    uint16_t fw;                        // majeur × 100 + mineur, 0 si inconnu
    uint8_t hash[WS_IDENT_HASH_LEN];    // empreinte de la montre (tout à 0 si inconnue)
} ws_ident_t;

bool ws_ident_decode(const uint8_t *buf, size_t len, ws_ident_t *out);
void ws_ident_encode(const ws_ident_t *m, uint8_t out[WS_LEN]);

// État du boîtier lu par le champ (caractéristique 7a1b0005-…, lecture) : 'S', version 1, drapeaux, CRC-8 des
// octets 0 à 2. Le champ affiche « Tapis non connecté » en rouge. Relais d'avant : caractéristique absente.
#define WS_STATUS_UUID128  0x9d,0x8c,0x7b,0x6a,0x4f,0x5e,0x2b,0x9d,0x8a,0x4f,0x6e,0x3c,0x05,0x00,0x1b,0x7a
#define WS_STATUS_LEN 4
#define WS_STATUS_MAGIC 0x53
#define WS_ST_VALID    0x01   // état de la carte principale reçu depuis moins de 3 s (sinon rien d'autre ne vaut)
#define WS_ST_TM_READY 0x02   // tapis connecté et prêt
#define WS_ST_NO_TM    0x04   // départ ou reprise refusé faute de tapis : chrono à arrêter puis relancer
#define WS_ST_WATCH    0x08   // suivi de la montre (mode « montre »)
void ws_status_encode(uint8_t flags, uint8_t out[WS_STATUS_LEN]);
// Numéro de pièce complet (« 006-B4313-00 ») et firmware (« 19.15 ») ; chaînes vides si inconnus.
void ws_ident_part(const ws_ident_t *m, char out[13]);
void ws_ident_fw(const ws_ident_t *m, char out[8]);
bool ws_ident_has_hash(const ws_ident_t *m);

#ifdef __cplusplus
}
#endif
