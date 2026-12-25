// Relais : silence pendant une mise à jour. Bluetooth arrêté, autres appareils ignorés, point d'accès ou Wi-Fi
// maison inutile coupé : la radio et la mémoire ne servent plus qu'à la mise à jour. On n'en sort que par un
// redémarrage (réussite ou échec).
#pragma once
#include <stdbool.h>
#include <stdint.h>

// Appareil qui lance la mise à jour (avant quiet_begin). port : sa connexion d'envoi, 0 pour GitHub (il peut
// alors continuer à lire l'avancement). via_ap : il passe par le point d'accès.
void quiet_set_peer(const uint8_t ip[4], uint16_t port, bool via_ap);
void quiet_begin(void);
bool quiet_on(void);
// Redémarre ; err : cause de l'échec, gardée en flash et redite au journal au démarrage (NULL : réussite).
void quiet_restart(const char *err, uint32_t delay_ms);
void quiet_start_report(void);   // au démarrage

// Mise à jour en cours, quel que soit le chemin (page, GitHub, fil) : rien ne doit être modifié.
bool relay_updating(void);
