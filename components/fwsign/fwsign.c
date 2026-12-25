// SPDX-License-Identifier: AGPL-3.0-or-later
#include "fwsign.h"
#include <stdio.h>
#include <string.h>
#include "sha256.h"

static const uint8_t TRUSTED[][32] = {
#include "trusted_keys.inc"
    {0},   // sentinelle (le tableau n'est jamais vide)
};

int fws_trusted_count(void) { return (int)(sizeof TRUSTED / sizeof TRUSTED[0]) - 1; }
const uint8_t *fws_trusted(int i) { return TRUSTED[i]; }

int fws_parse_version(const char *v, uint32_t *out)
{
    unsigned a, b, c;
    int n = 0;
    if (!v || v[0] != 'v' || sscanf(v + 1, "%u.%u.%u%n", &a, &b, &c, &n) != 3 || n == 0) return 0;
    if (a > 999 || b > 999 || c > 999) return 0;
    *out = a * 1000000u + b * 1000u + c;
    return 1;
}

bool fws_version_older(const char *new_ver, const char *running_ver)
{
    uint32_t n, r;
    return fws_parse_version(new_ver, &n) && fws_parse_version(running_ver, &r) && n < r;
}

void fws_key_digest(const uint8_t *key_struct, uint8_t out[32]) { tl_sha256(key_struct, FWS_KEY_STRUCT_LEN, out); }

// CRC-32 (polynôme réfléchi 0xEDB88320, comme zlib et esp_rom_crc32_le(0, …)).
static uint32_t crc32(const uint8_t *p, int n)
{
    uint32_t c = 0xFFFFFFFFu;
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

bool fws_block(const uint8_t sector[FWS_SECTOR], int i, const uint8_t **digest, const uint8_t **key,
               const uint8_t **sig)
{
    if (i < 0 || i > 2) return false;
    const uint8_t *b = sector + i * FWS_BLOCK_LEN;
    if (b[0] != 0xE7 || b[1] != 0x02) return false;
    const int crc_off = 4 + 32 + FWS_KEY_STRUCT_LEN + 384;   // 1196 octets couverts
    uint32_t want = (uint32_t)b[crc_off] | (uint32_t)b[crc_off + 1] << 8 | (uint32_t)b[crc_off + 2] << 16 |
                    (uint32_t)b[crc_off + 3] << 24;
    if (crc32(b, crc_off) != want) return false;
    *digest = b + 4;
    *key = b + 36;
    *sig = b + 36 + FWS_KEY_STRUCT_LEN;
    return true;
}

#ifdef ESP_PLATFORM
#include <stdlib.h>
#include "esp_app_desc.h"
#include "esp_image_format.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_ota_ops.h"
#include "psa/crypto.h"

static const char *TAG = "fwsign";

static bool sig_sector(const esp_partition_t *p, uint8_t *sector, uint32_t *data_len)
{
    esp_partition_pos_t pos = {.offset = p->address, .size = p->size};
    esp_image_metadata_t md;
    if (esp_image_get_metadata(&pos, &md) != ESP_OK) return false;
    uint32_t off = (md.image_len + FWS_SECTOR - 1) & ~(uint32_t)(FWS_SECTOR - 1);
    if (off + FWS_SECTOR > p->size) return false;
    *data_len = off;
    return esp_partition_read(p, off, sector, FWS_SECTOR) == ESP_OK;
}

// Clé RSA publique au format DER (RSAPublicKey) attendu par PSA : SEQUENCE { INTEGER n, INTEGER e }.
static size_t rsa_der(const uint8_t *key, uint8_t *out)
{
    uint8_t ebe[5];
    uint32_t e = (uint32_t)key[384] | (uint32_t)key[385] << 8 | (uint32_t)key[386] << 16 | (uint32_t)key[387] << 24;
    int el = 0;
    ebe[0] = 0;
    for (int s = 24; s >= 0; s -= 8)
        if (el || (e >> s) & 0xFF) ebe[1 + el++] = (uint8_t)(e >> s);
    const uint8_t *ep = ebe + 1;
    if (ep[0] & 0x80) ep--, el++;   // entier positif
    size_t k = 0;
    out[k++] = 0x30, out[k++] = 0x82;
    size_t len = 4 + 1 + 384 + 2 + (size_t)el;
    out[k++] = (uint8_t)(len >> 8), out[k++] = (uint8_t)len;
    out[k++] = 0x02, out[k++] = 0x82, out[k++] = 0x01, out[k++] = 0x81, out[k++] = 0x00;
    for (int i = 0; i < 384; i++) out[k++] = key[383 - i];   // n : petit-boutiste dans le bloc
    out[k++] = 0x02, out[k++] = (uint8_t)el;
    memcpy(out + k, ep, (size_t)el);
    return k + (size_t)el;
}

// 0 : signature valide ; sinon code PSA (mémoire, clé illisible, signature fausse).
static int pss_ok(const uint8_t *key, const uint8_t *sig, const uint8_t digest[32])
{
    static uint8_t der[400], sbe[384];
    size_t dl = rsa_der(key, der);
    for (int i = 0; i < 384; i++) sbe[i] = sig[383 - i];
    psa_status_t st = psa_crypto_init();
    if (st != PSA_SUCCESS) return (int)st;
    psa_key_attributes_t a = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&a, PSA_KEY_TYPE_RSA_PUBLIC_KEY);
    psa_set_key_usage_flags(&a, PSA_KEY_USAGE_VERIFY_HASH);
    psa_set_key_algorithm(&a, PSA_ALG_RSA_PSS(PSA_ALG_SHA_256));
    psa_key_id_t id;
    st = psa_import_key(&a, der, dl, &id);
    if (st != PSA_SUCCESS) {
        ESP_LOGW(TAG, "cle RSA illisible (%d)", (int)st);
        return (int)st;
    }
    st = psa_verify_hash(id, PSA_ALG_RSA_PSS(PSA_ALG_SHA_256), digest, 32, sbe, sizeof sbe);
    psa_destroy_key(id);
    return (int)st;
}

static bool trusted(const uint8_t kd[32], const uint8_t *running_kd)
{
    for (int i = 0; i < fws_trusted_count(); i++)
        if (!memcmp(kd, TRUSTED[i], 32)) return true;
    return running_kd && !memcmp(kd, running_kd, 32);
}

const char *fws_check_partition(const esp_partition_t *part, uint32_t received)
{
    esp_app_desc_t d;
    memset(&d, 0, sizeof d);
    if (esp_ota_get_partition_description(part, &d) == ESP_OK &&
        fws_version_older(d.version, esp_app_get_description()->version)) {
        ESP_LOGW(TAG, "%s refusee : plus ancienne que %s", d.version, esp_app_get_description()->version);
        return "version plus ancienne que celle installee (retour en arriere : par USB)";
    }
    uint8_t *sector = malloc(FWS_SECTOR);
    if (!sector) return "memoire insuffisante";
    const char *why = "image non signee";
    uint32_t len;
    // Clé du 1er bloc de l'image qui tourne (développement : clé propre au développeur).
    uint8_t run_kd[32];
    bool have_run = false;
    const uint8_t *dg, *key, *sig;
    const esp_partition_t *run = esp_ota_get_running_partition();
    if (run && sig_sector(run, sector, &len) && fws_block(sector, 0, &dg, &key, &sig)) {
        fws_key_digest(key, run_kd);
        have_run = true;
    }
    // Le secteur de signature doit faire partie des octets reçus : sinon on lirait ce qui restait
    // dans la partition (bloc d'une image précédente).
    if (!sig_sector(part, sector, &len) || len + FWS_SECTOR > received) goto out;
    // Empreinte de l'image (jusqu'au secteur de signature).
    // Tampon pris le temps du calcul : il ne sert qu'aux mises à jour, la RAM manque le reste du temps (relais).
    enum { RD = 2048 };
    uint8_t *buf = malloc(RD);
    if (!buf) {
        why = "memoire insuffisante";
        goto out;
    }
    tl_sha256_t c;
    tl_sha256_init(&c);
    for (uint32_t off = 0; off < len; off += RD) {
        uint32_t n = len - off < RD ? len - off : RD;
        if (esp_partition_read(part, off, buf, n) != ESP_OK) {
            free(buf);
            why = "lecture de la flash";
            goto out;
        }
        tl_sha256_update(&c, buf, n);
    }
    free(buf);
    uint8_t digest[32];
    tl_sha256_final(&c, digest);
    why = "image signee par une cle inconnue";
    for (int i = 0; i < 3; i++) {
        if (!fws_block(sector, i, &dg, &key, &sig)) {
            // En-tête de bloc présent mais CRC faux : bloc abîmé, pas une clé inconnue.
            const uint8_t *b = sector + i * FWS_BLOCK_LEN;
            if (b[0] == 0xE7 && b[1] == 0x02 && i == 0) why = "bloc de signature abime (CRC faux)";
            continue;
        }
        uint8_t kd[32];
        fws_key_digest(key, kd);
        if (!trusted(kd, have_run ? run_kd : NULL)) continue;
        if (memcmp(dg, digest, 32)) {
            why = "empreinte differente : image abimee ou incomplete";
            continue;
        }
        int st = pss_ok(key, sig, digest);
        if (st) {
            static char w[72];
            snprintf(w, sizeof w, st == PSA_ERROR_INSUFFICIENT_MEMORY ? "memoire insuffisante pour verifier (%d, %u libres)"
                     : "signature RSA fausse (%d, %u libres)", st, (unsigned)esp_get_free_heap_size());
            why = w;
            continue;
        }
        ESP_LOGI(TAG, "%s : signature %d valide (cle %02x%02x%02x%02x…)", d.version, i, kd[0], kd[1], kd[2], kd[3]);
        why = NULL;
        break;
    }
out:
    free(sector);
    if (why) ESP_LOGW(TAG, "image refusee : %s", why);
    return why;
}
#endif
