#include "watchstep.h"
#include "sha256.h"
#include <string.h>

uint8_t ws_crc8(const uint8_t *b, size_t n)
{
    uint8_t c = 0;
    for (size_t i = 0; i < n; i++) {
        c ^= b[i];
        for (int k = 0; k < 8; k++) c = (uint8_t)((c & 0x80) ? (c << 1) ^ 0x07 : (c << 1));
    }
    return c;
}

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static void wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }

static bool step_ok(const ws_step_t *s)
{
    if (s->type > WS_T_HR || s->dur_type > WS_D_DISTANCE) return false;
    if (s->type == WS_T_SPEED && (s->lo > 3000 || s->hi > 3000)) return false;
    if (s->type == WS_T_HR && (s->lo > 250 || s->hi > 250)) return false;
    return true;
}

bool ws_decode(const uint8_t *b, size_t len, ws_msg_t *m)
{
    if (!b || !m || len != WS_LEN) return false;
    if (b[0] != WS_MAGIC || b[1] != WS_VERSION) return false;
    if (ws_crc8(b, WS_LEN - 1) != b[WS_LEN - 1]) return false;
    memset(m, 0, sizeof(*m));
    m->seq = b[2];
    m->workout_active = b[3] & 1;
    m->next_valid = (b[3] >> 1) & 1;
    m->timer = (b[3] >> 4) & 0x0F;
    m->index = b[4];
    m->cur.type = b[5] & 0x0F;
    m->cur.dur_type = b[5] >> 4;
    m->cur.lo = rd16(b + 6);
    m->cur.hi = rd16(b + 8);
    m->cur.dur = rd16(b + 10);
    m->next.type = b[12] & 0x0F;
    m->next.dur_type = b[12] >> 4;
    m->next.lo = rd16(b + 13);
    m->next.hi = rd16(b + 15);
    m->next.dur = rd16(b + 17);
    if (b[3] & 0x0C) return false;   // bits réservés
    if (m->timer > WS_TIMER_ON) return false;
    return step_ok(&m->cur) && step_ok(&m->next);
}

void ws_encode(const ws_msg_t *m, uint8_t b[WS_LEN])
{
    memset(b, 0, WS_LEN);
    b[0] = WS_MAGIC;
    b[1] = WS_VERSION;
    b[2] = m->seq;
    b[3] = (uint8_t)((m->workout_active ? 1 : 0) | (m->next_valid ? 2 : 0) | ((m->timer & 0x0F) << 4));
    b[4] = m->index;
    b[5] = (uint8_t)((m->cur.type & 0x0F) | (m->cur.dur_type << 4));
    wr16(b + 6, m->cur.lo);
    wr16(b + 8, m->cur.hi);
    wr16(b + 10, m->cur.dur);
    b[12] = (uint8_t)((m->next.type & 0x0F) | (m->next.dur_type << 4));
    wr16(b + 13, m->next.lo);
    wr16(b + 15, m->next.hi);
    wr16(b + 17, m->next.dur);
    b[WS_LEN - 1] = ws_crc8(b, WS_LEN - 1);
}

static uint16_t mid(uint16_t lo, uint16_t hi)
{
    if (lo == 0) return hi;
    if (hi == 0) return lo;
    return (uint16_t)(((uint32_t)lo + hi + 1) / 2);
}

uint16_t ws_speed_mid(const ws_step_t *s) { return mid(s->lo, s->hi); }
uint8_t ws_hr_mid(const ws_step_t *s) { return (uint8_t)mid(s->lo, s->hi); }

bool ws_timer_running(uint8_t t) { return t == WS_TIMER_ON; }

void ws_auth_tag(const char *code, const uint8_t nonce[WS_NONCE_LEN], uint8_t tag[WS_TAG_LEN])
{
    uint8_t m[7 + WS_NONCE_LEN], d[32];
    memcpy(m, "TLAUTH1", 7);
    memcpy(m + 7, nonce, WS_NONCE_LEN);
    tl_hmac_sha256((const uint8_t *)code, strlen(code), m, sizeof m, d);
    memcpy(tag, d, WS_TAG_LEN);
}

// ---------- identification de la montre (spécification d'essai, § 5.2) ----------

static bool part_char(uint8_t c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z'); }

bool ws_ident_decode(const uint8_t *b, size_t len, ws_ident_t *m)
{
    if (!b || !m || len != WS_LEN) return false;
    if (b[0] != WS_IDENT_MAGIC || b[1] != WS_IDENT_VERSION) return false;
    if (ws_crc8(b, WS_LEN - 1) != b[WS_LEN - 1]) return false;
    if (b[17] || b[18]) return false;   // réservés
    for (int i = 0; i < 5; i++)
        if (!part_char(b[2 + i])) return false;
    memset(m, 0, sizeof *m);
    if (memcmp(b + 2, "00000", 5)) memcpy(m->part, b + 2, 5);
    m->fw = rd16(b + 7);
    memcpy(m->hash, b + 9, WS_IDENT_HASH_LEN);
    return true;
}

void ws_ident_encode(const ws_ident_t *m, uint8_t out[WS_LEN])
{
    memset(out, 0, WS_LEN);
    out[0] = WS_IDENT_MAGIC;
    out[1] = WS_IDENT_VERSION;
    size_t n = strlen(m->part);
    memcpy(out + 2, n == 5 ? m->part : "00000", 5);
    wr16(out + 7, m->fw);
    memcpy(out + 9, m->hash, WS_IDENT_HASH_LEN);
    out[WS_LEN - 1] = ws_crc8(out, WS_LEN - 1);
}

void ws_status_encode(uint8_t flags, uint8_t out[WS_STATUS_LEN])
{
    out[0] = WS_STATUS_MAGIC;
    out[1] = 1;
    out[2] = flags;
    out[3] = ws_crc8(out, 3);
}

void ws_ident_part(const ws_ident_t *m, char out[13])
{
    out[0] = 0;
    if (strlen(m->part) != 5) return;
    memcpy(out, "006-", 4);
    memcpy(out + 4, m->part, 5);
    memcpy(out + 9, "-00", 4);
}

void ws_ident_fw(const ws_ident_t *m, char out[8])
{
    out[0] = 0;
    if (!m->fw) return;
    unsigned maj = m->fw / 100u, min = m->fw % 100u;
    // « 19.15 », « 19.05 » ; chiffres seulement (motif du schéma : 1 à 3 chiffres par partie)
    out[0] = 0;
    char *p = out;
    if (maj >= 100) *p++ = (char)('0' + maj / 100);
    if (maj >= 10) *p++ = (char)('0' + maj / 10 % 10);
    *p++ = (char)('0' + maj % 10);
    *p++ = '.';
    *p++ = (char)('0' + min / 10);
    *p++ = (char)('0' + min % 10);
    *p = 0;
}

bool ws_ident_has_hash(const ws_ident_t *m)
{
    for (int i = 0; i < WS_IDENT_HASH_LEN; i++)
        if (m->hash[i]) return true;
    return false;
}
