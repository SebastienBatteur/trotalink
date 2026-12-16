// Ce que la carte principale échange avec le relais, qui sert la page web :
// état (2 fois par seconde), journal, historique, actions de la page, commandes de console.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void remote_tick(uint32_t now_ms);
void remote_on_msg(uint8_t kind, uint8_t id, const uint8_t *d, size_t n);
void remote_event(const char *text);
// Commande pour le relais (code_efface, wifi_oublie, wifi) ; false sans réponse en 3 s.
bool remote_relay_cmd(const char *cmd, char *out, size_t n);
