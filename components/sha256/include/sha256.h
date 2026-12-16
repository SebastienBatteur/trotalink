// SHA-256 et HMAC-SHA-256 (FIPS 180-4, RFC 2104), sans dépendance : testés sur PC.
// Servent au code d'accès de la page et à l'authentification des messages montre → relais.
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t h[8];
    uint64_t len;
    uint8_t buf[64];
    size_t n;
} tl_sha256_t;

void tl_sha256_init(tl_sha256_t *c);
void tl_sha256_update(tl_sha256_t *c, const void *data, size_t len);
void tl_sha256_final(tl_sha256_t *c, uint8_t out[32]);
void tl_sha256(const void *data, size_t len, uint8_t out[32]);
void tl_hmac_sha256(const uint8_t *key, size_t key_len, const void *msg, size_t msg_len, uint8_t out[32]);
// Comparaison en temps constant.
int tl_ct_equal(const uint8_t *a, const uint8_t *b, size_t n);

#ifdef __cplusplus
}
#endif
