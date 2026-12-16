// « Code montre » : authentifie le champ de données Connect IQ auprès du relais (voir
// WS_AUTH_UUID128 dans watchstep.h). Facultatif : sans code, toute montre est acceptée.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool watchauth_has_code(void);
// NULL si OK, sinon le motif. Chaîne vide : supprime le code.
const char *watchauth_set_code(const char *code);
void watchauth_code(char *out, size_t n);   // code montre (sauvegarde de la configuration)
// true si tag est la bonne réponse au défi nonce.
bool watchauth_check(const uint8_t *nonce, const uint8_t *tag);
