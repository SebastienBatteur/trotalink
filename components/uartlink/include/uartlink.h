// Liaison UART entre les deux cartes (ESP-IDF), commune à la carte principale et au relais :
// trames de components/link, messages longs, mise à jour de l'autre carte dans les deux sens.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "link.h"

#define UARTLINK_WHY_MAX 96   // raison d'un refus renvoyée dans l'accusé (0 final compris)

typedef struct {
    void (*on_frame)(const link_parser_t *p);   // trames autres que LINK_MSG et mise à jour
    void (*on_msg)(uint8_t kind, uint8_t id, const uint8_t *d, size_t n);   // d terminé par 0
    const char *(*ota_allow)(void);              // NULL : mise à jour permise maintenant ; sinon la raison du refus
    void (*tick)(uint32_t now_ms);               // appelé au moins toutes les 50 ms
} uartlink_cb_t;

// msg_cap : taille du plus long message reçu. Les rappels tournent dans la tâche de réception.
void uartlink_start(const uartlink_cb_t *cb, size_t msg_cap);
void uartlink_send(uint8_t type, const void *p, size_t n);
// Un message entier part d'un bloc (ses morceaux ne se mélangent pas à ceux d'un autre message).
void uartlink_send_msg(uint8_t kind, uint8_t id, const void *d, size_t n);

// Envoi d'une image à l'autre carte (à appeler hors de la tâche de réception).
// begin : false si l'autre carte refuse (bande en marche…) ou ne répond pas.
bool uartlink_ota_begin(uint32_t size);
bool uartlink_ota_write(const uint8_t *d, size_t n);
bool uartlink_ota_end(void);   // l'autre carte redémarre sur la nouvelle image
void uartlink_ota_abort(void);
// Après un échec de begin/write/end : raison donnée par l'autre carte (texte), ou « pas de reponse ».
const char *uartlink_ota_error(void);

bool uartlink_ota_sending(void);
bool uartlink_ota_receiving(void);
// Réservation de la partition de mise à jour de cette carte : une seule installation à la fois (par le fil, la page
// ou GitHub). Gardée jusqu'à l'échec ou au redémarrage.
bool uartlink_ota_claim(void);
void uartlink_ota_unclaim(void);
