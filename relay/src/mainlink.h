// Relais : liaison avec la carte principale (UART) — étapes de la montre vers elle, son état,
// son journal et son historique vers la page, actions de la page vers elle.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void mainlink_start(void);
void mainlink_send_step(const uint8_t *msg, size_t n);
// Identification de la montre (message 'I' vérifié), transmise telle quelle.
void mainlink_send_ident(const uint8_t *msg, size_t n);
void mainlink_forget_ident(void);   // montre déconnectée
bool mainlink_present(void);
// Dernier état JSON de la carte principale s'il a moins de max_age_ms ; retourne sa longueur, 0 sinon.
size_t mainlink_state(char *out, size_t n, uint32_t max_age_ms);
// Drapeaux WS_ST_* pour le champ de la montre, d'après l'état de la carte principale (0 : état vieux de 3 s ou plus).
uint8_t mainlink_watch_status(void);
// Empreinte (8 octets) et version de l'image de la carte principale (PING). false si inconnues.
bool mainlink_main_image(uint8_t sha8[8], char *ver, size_t vn);
// Derniers résultats de l'essai du matériel (JSON de la carte principale) ; 0 s'il n'y en a pas.
size_t mainlink_essai(char *out, size_t n);
// Profils par montre (JSON de la carte principale) ; 0 s'il n'y en a pas encore.
size_t mainlink_profiles(char *out, size_t n);
// Action de la page exécutée par la carte principale ; réponse JSON dans out. false sans réponse.
bool mainlink_call(const char *path, const char *body, char *out, size_t n, uint32_t timeout_ms);
// Remise à zéro complète du relais : efface toute sa NVS (code d'accès et jetons, Wi-Fi maison,
// mot de passe du point d'accès, code montre, parcours, journal) puis redémarre ~1,5 s plus tard.
// NULL si lancée, sinon la raison du refus (mise à jour en cours).
const char *relay_factory_reset(void);
