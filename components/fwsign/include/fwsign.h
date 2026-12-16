// Vérification des mises à jour : signature et version (les deux cartes).
//
// Signature : bloc Secure Boot V2 (RSA-3072 PSS, SHA-256) ajouté par espsecure (tools/signer.py),
// vérifié par le firmware lui-même, sans secure boot matériel ni eFuse. Une nouvelle image est
// acceptée si un de ses blocs est signé par une clé de confiance :
//   - les clés publiques compilées dans le firmware (trusted_keys.inc, écrit par tools/cles.py) :
//     la clé du projet et une clé de secours gardée hors ligne ;
//   - la clé du 1er bloc de l'image qui tourne (versions de développement signées par une autre clé).
// ESP-IDF ne sait faire confiance qu'à cette dernière sans secure boot : impossible alors de changer
// de clé sans USB, d'où cette vérification maison. Changer de clé : publier une version signée par
// une clé de confiance dont trusted_keys.inc ne contient plus l'ancienne.
//
// Version : une image publiée plus ancienne (vX.Y.Z) que celle qui tourne est refusée (retour à une
// version qui avait une faille). Les versions sans numéro (développement) ne sont pas comparées.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FWS_KEY_STRUCT_LEN 776   // n[384], e u32, rinv[384], mdash u32 (petit-boutiste)
#define FWS_BLOCK_LEN 1216
#define FWS_SECTOR 4096

// Fonctions pures (testées sur PC).
// "v1.2.3…" → 1 et *out = 1·10⁶ + 2·10³ + 3 ; sinon 0.
int fws_parse_version(const char *v, uint32_t *out);
// true si les deux versions sont numérotées et la nouvelle strictement plus ancienne.
bool fws_version_older(const char *new_ver, const char *running_ver);
// Empreinte d'une clé (SHA-256 de la structure de clé du bloc), comme espsecure digest-sbv2-public-key.
void fws_key_digest(const uint8_t *key_struct, uint8_t out[32]);
// Bloc de signature n° i du secteur : forme et CRC valables ; *key et *sig pointent dans le bloc.
bool fws_block(const uint8_t sector[FWS_SECTOR], int i, const uint8_t **digest, const uint8_t **key,
               const uint8_t **sig);
// Clés compilées dans le firmware.
int fws_trusted_count(void);
const uint8_t *fws_trusted(int i);

#ifdef ESP_PLATFORM
#include "esp_partition.h"
// Image écrite dans la partition (après esp_ota_end), received = octets reçus : NULL si elle peut
// démarrer, sinon le motif.
const char *fws_check_partition(const esp_partition_t *part, uint32_t received);
#endif

#ifdef __cplusplus
}
#endif
