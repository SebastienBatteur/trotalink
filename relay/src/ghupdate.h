// Mises à jour depuis les releases GitHub du projet (Wi-Fi de la maison nécessaire).
// Vérification automatique toutes les 12 h et à la demande ; l'installation est toujours
// demandée depuis la page (jamais automatique) et refusée si la bande tourne.
#pragma once
#include <stdbool.h>
#include <stddef.h>

void ghu_start(void);
void ghu_request_check(void);
// Retourne NULL si l'installation est lancée, sinon le motif du refus.
const char *ghu_request_install(void);
size_t ghu_status_json(char *out, size_t n);
