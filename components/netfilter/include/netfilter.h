// Mise à jour en cours : quels paquets IPv4 reçus garder ? Les autres sont jetés dès leur arrivée, pour qu'ils
// n'occupent pas les tampons de réception Wi-Fi du relais (8 : tous pris, il n'entend plus rien ; mesuré le
// 2026-12-25). Logique pure, testée sur PC ; appelée par relay/src/quiet.c.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t peer[4];      // appareil qui a lancé la mise à jour
    uint16_t peer_port;   // envoi par la page : sa connexion seulement ; 0 : toutes ses connexions
    bool internet;        // installation depuis GitHub : réponses des serveurs (HTTPS, DNS)
} nf_rule_t;

// ip : début du paquet (en-tête IPv4), n : octets d'un seul tenant. Illisible : gardé (lwIP le jettera).
bool nf_keep(const nf_rule_t *r, const uint8_t *ip, size_t n);
