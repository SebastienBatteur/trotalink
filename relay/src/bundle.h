// Paquet de mise à jour unique (fichier trotalink-vX.Y.Z.bin des releases) :
//   "TLBUNDL1"  taille du relais (u32 LE)  taille de la carte principale (u32 LE)
//   image du relais  image de la carte principale
// Lu au fil de l'eau (envoi depuis la page ou téléchargement GitHub) : le relais écrit sa propre
// image, puis transmet celle de la carte principale par le fil. Une image identique à celle qui
// tourne n'est pas réinstallée. Refusé si la bande tourne ou si une séance est en cours.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BUNDLE_MAGIC "TLBUNDL1"
#define BUNDLE_HDR 16

// Lit au plus max octets ; > 0 : octets lus, 0 : fin, < 0 : erreur.
typedef int (*bundle_read_fn)(void *ctx, uint8_t *buf, int max);

// NULL si tout est installé (ou déjà à jour) ; sinon le motif. *restart : le relais doit redémarrer
// (après avoir répondu à la page).
const char *bundle_install(bundle_read_fn rd, void *ctx, bool *restart);
bool bundle_busy(void);
void bundle_status(char *out, size_t n);
