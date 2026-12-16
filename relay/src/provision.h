// Configuration du Wi-Fi maison par Bluetooth, avec l'app gratuite « ESP BLE Provisioning »
// d'Espressif (iPhone et Android), comme les balances Garmin ou les home trainers Wahoo.
//
// Le relais démarre dans un mode à part (pas de page, pas de service « étape » pour la montre)
// qui annonce « PROV_Trotalink » pendant 5 min, reçoit le réseau et son mot de passe (liaison
// chiffrée, code de possession = mot de passe du point d'accès), les essaie, les enregistre puis
// redémarre normalement. Déclenché :
//  - une seule fois, au premier démarrage sans Wi-Fi maison (3 min) ;
//  - par un appui court sur le bouton BOOT du relais ;
//  - par le bouton « Configurer par Bluetooth » de la page.
// Refusé si la bande tourne ou si une séance est en cours (le relais transmet les étapes).
#pragma once
#include <stdbool.h>

extern volatile bool g_provisioning;   // voyant : clignotement 2 Hz

bool provision_pending(void);          // ce démarrage doit-il être en mode configuration ?
void provision_run(void);              // ne revient pas : redémarre le relais à la fin
const char *provision_can_start(void); // NULL si possible, sinon le motif du refus
void provision_request(void);          // enregistre la demande et redémarre
