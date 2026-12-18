// Trames UART entre la carte principale et le relais :
//   A5 5A type len payload[len] crc16_lo crc16_hi
// CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF) sur type, len et payload.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LINK_SYNC1 0xA5
#define LINK_SYNC2 0x5A
#define LINK_MAX_PAYLOAD 250
#define LINK_MAX_FRAME (LINK_MAX_PAYLOAD + 6)
// 460 800 bauds : l'état de la carte principale (≈ 1,2 Ko) part 2 fois par seconde vers le relais,
// et une mise à jour de la carte principale (≈ 800 Ko) passe par ce fil.
#ifndef LINK_BAUD   // surchargeable à la compilation (passage d'une vitesse à l'autre, voir CLAUDE.md)
#define LINK_BAUD 460800
#endif

enum {
    LINK_STEP = 0x01,
    LINK_HELLO = 0x02,
    LINK_IDENT = 0x03,   // relais -> principale : identification de la montre (20 octets, ws_ident_*)
    LINK_PING = 0x10,
    LINK_OTA_BEGIN = 0x20,
    LINK_OTA_DATA = 0x21,
    LINK_OTA_END = 0x22,
    LINK_OTA_ACK = 0x2F,
    LINK_MSG = 0x30,   // morceau d'un message long (voir link_msg_*)
};

// Messages longs : en-tête de 4 octets dans chaque trame LINK_MSG
//   kind, id, seq (0, 1, 2…), drapeaux (b0 = dernier morceau), puis les données.
enum {
    MSG_STATE = 1,        // principale -> relais : état JSON (2 fois par seconde)
    MSG_EVENT = 2,        // principale -> relais : texte d'un événement du journal
    MSG_HIST = 3,         // principale -> relais : point d'historique (9 octets)
    MSG_HIST_RESET = 4,   // principale -> relais : nouvelle séance
    MSG_CALL = 5,         // relais -> principale : "chemin\0corps" d'une action de la page
    MSG_RESULT = 6,       // principale -> relais : réponse JSON d'un MSG_CALL (même id)
    MSG_CMD = 7,          // principale -> relais : commande de la console (code_efface, wifi…)
    MSG_CMD_RESULT = 8,   // relais -> principale : texte de la réponse
    MSG_ESSAI = 9,        // principale -> relais : résultats de l'essai du matériel (JSON)
    MSG_PROF = 10,        // principale -> relais : profils par montre (JSON), à chaque changement et toutes les 10 s
};
#define LINK_MSG_HDR 4
#define LINK_MSG_DATA (LINK_MAX_PAYLOAD - LINK_MSG_HDR)

typedef struct {
    uint8_t *buf;
    size_t cap, len;
    uint8_t kind, id, seq;
    bool active;
} link_msg_rx_t;

void link_msg_init(link_msg_rx_t *r, uint8_t *buf, size_t cap);
// Donne le contenu d'une trame LINK_MSG ; retourne true quand un message est complet
// (r->kind, r->id, r->buf, r->len valides jusqu'au prochain appel). Un morceau manquant ou
// un message trop long fait perdre ce message seulement.
bool link_msg_feed(link_msg_rx_t *r, const uint8_t *p, size_t n);

#define LINK_OTA_CHUNK 240

uint16_t link_crc16(const uint8_t *buf, size_t len, uint16_t crc);
// Encode une trame ; retourne la longueur totale, 0 si payload trop long.
size_t link_encode(uint8_t type, const uint8_t *payload, size_t len, uint8_t *out, size_t out_len);

typedef struct {
    uint8_t state;
    uint8_t type, len;
    uint8_t pos;
    uint8_t buf[LINK_MAX_PAYLOAD];
    uint8_t crc_lo;
    uint32_t frames_ok, frames_bad;
} link_parser_t;

void link_parser_init(link_parser_t *p);
// Donne un octet ; retourne true quand une trame valide est complète
// (type, len, buf valides jusqu'au prochain appel).
bool link_parser_feed(link_parser_t *p, uint8_t byte);

#ifdef __cplusplus
}
#endif
