// SPDX-License-Identifier: AGPL-3.0-or-later
#include "pageauth.h"
#include <stdio.h>
#include <string.h>
#include "sha256.h"

void pa_derive(const uint8_t salt[PA_SALT_LEN], const char *code, uint8_t out[PA_KEY_LEN])
{
    tl_hmac_sha256(salt, PA_SALT_LEN, code, strlen(code), out);
    for (int i = 0; i < PA_ITER; i++) tl_hmac_sha256(salt, PA_SALT_LEN, out, PA_KEY_LEN, out);
}

static void tagged(const uint8_t key[PA_KEY_LEN], const char *tag, const uint8_t nonce[PA_NONCE_LEN],
                   const uint8_t *extra, int extra_len, uint8_t out[PA_KEY_LEN])
{
    uint8_t m[8 + PA_NONCE_LEN + PA_KEY_LEN];
    int t = (int)strlen(tag);
    memcpy(m, tag, (size_t)t);
    memcpy(m + t, nonce, PA_NONCE_LEN);
    if (extra_len) memcpy(m + t + PA_NONCE_LEN, extra, (size_t)extra_len);
    tl_hmac_sha256(key, PA_KEY_LEN, m, (size_t)(t + PA_NONCE_LEN + extra_len), out);
}

void pa_login_resp(const uint8_t h[PA_KEY_LEN], const uint8_t nonce[PA_NONCE_LEN], uint8_t out[PA_KEY_LEN])
{
    tagged(h, "TLLOGIN1", nonce, NULL, 0, out);
}

void pa_change_seal(const uint8_t h_old[PA_KEY_LEN], const uint8_t nonce[PA_NONCE_LEN],
                    const uint8_t h_new[PA_KEY_LEN], uint8_t enc[PA_KEY_LEN], uint8_t mac[PA_KEY_LEN])
{
    uint8_t ks[PA_KEY_LEN];
    tagged(h_old, "TLNEW1", nonce, NULL, 0, ks);
    for (int i = 0; i < PA_KEY_LEN; i++) enc[i] = h_new[i] ^ ks[i];
    tagged(h_old, "TLCHG1", nonce, enc, PA_KEY_LEN, mac);
}

bool pa_change_open(const uint8_t h_old[PA_KEY_LEN], const uint8_t nonce[PA_NONCE_LEN],
                    const uint8_t enc[PA_KEY_LEN], const uint8_t mac[PA_KEY_LEN], uint8_t h_new[PA_KEY_LEN])
{
    uint8_t want[PA_KEY_LEN], ks[PA_KEY_LEN];
    tagged(h_old, "TLCHG1", nonce, enc, PA_KEY_LEN, want);
    if (!tl_ct_equal(want, mac, PA_KEY_LEN)) return false;
    tagged(h_old, "TLNEW1", nonce, NULL, 0, ks);
    for (int i = 0; i < PA_KEY_LEN; i++) h_new[i] = enc[i] ^ ks[i];
    return true;
}

void pa_dev_key(const uint8_t h[PA_KEY_LEN], const uint8_t nonce[PA_NONCE_LEN], const uint8_t id[PA_DEV_LEN],
                uint8_t k[PA_KEY_LEN])
{
    tagged(h, "TLDEV1", nonce, id, PA_DEV_LEN, k);
}

bool pa_req_mac(const uint8_t k[PA_KEY_LEN], const char *method, const char *uri, const char *ctr,
                const char *body_hex, uint8_t mac[PA_KEY_LEN])
{
    char m[16 + 8 + PA_MAX_URI + 24 + 2 * PA_KEY_LEN + 8];
    size_t lm = strlen(method), lu = strlen(uri), lc = strlen(ctr), lb = strlen(body_hex);
    if (lm > 7 || lu > PA_MAX_URI || lc > 20 || lb > 2 * PA_KEY_LEN) return false;
    size_t n = 0;
    memcpy(m + n, "TLREQ1\n", 7), n += 7;
    memcpy(m + n, method, lm), n += lm, m[n++] = '\n';
    memcpy(m + n, uri, lu), n += lu, m[n++] = '\n';
    memcpy(m + n, ctr, lc), n += lc, m[n++] = '\n';
    memcpy(m + n, body_hex, lb), n += lb;
    tl_hmac_sha256(k, PA_KEY_LEN, m, n, mac);
    return true;
}

void pa_xor(const uint8_t k[PA_KEY_LEN], const char *ctr, const char *field, uint8_t *data, int n)
{
    char m[80];
    uint8_t ks[PA_KEY_LEN];
    for (int b = 0; b * PA_KEY_LEN < n; b++) {
        int l = snprintf(m, sizeof m, "TLENC1\n%.20s\n%.24s\n%d", ctr, field, b);
        tl_hmac_sha256(k, PA_KEY_LEN, m, (size_t)l, ks);
        for (int i = 0; i < PA_KEY_LEN && b * PA_KEY_LEN + i < n; i++) data[b * PA_KEY_LEN + i] ^= ks[i];
    }
}

bool pa_parse_ctr(const char *s, uint64_t *out)
{
    uint64_t v = 0;
    int i = 0;
    for (; s && s[i]; i++) {
        if (s[i] < '0' || s[i] > '9' || i >= 19) return false;
        v = v * 10 + (uint64_t)(s[i] - '0');
    }
    if (i == 0) return false;
    *out = v;
    return true;
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool pa_from_hex(const char *s, uint8_t *out, int n)
{
    if (!s) return false;
    for (int i = 0; i < n; i++) {
        int a = hexval(s[2 * i]), b = a < 0 ? -1 : hexval(s[2 * i + 1]);
        if (a < 0 || b < 0) return false;
        out[i] = (uint8_t)(a << 4 | b);
    }
    return s[2 * n] == 0;
}

static bool host_eq(const char *s, size_t n, const char *want)
{
    if (strlen(want) != n) return false;
    for (size_t i = 0; i < n; i++) {
        char c = s[i] >= 'A' && s[i] <= 'Z' ? (char)(s[i] + 32) : s[i];
        if (c != want[i]) return false;
    }
    return true;
}

bool pa_host_ok(const char *h)
{
    if (!h) return false;
    size_t n = strcspn(h, ":");
    if (h[n] == ':') {   // port : des chiffres seulement
        size_t d = strspn(h + n + 1, "0123456789");
        if (!d || d > 5 || h[n + 1 + d]) return false;
    }
    if (n && h[n - 1] == '.') n--;   // « trotalink.local. » : même nom
    if (!n) return false;
    if (h[0] >= '0' && h[0] <= '9') {
        int parts = 0;
        for (size_t i = 0; i < n;) {
            int v = 0, d = 0;
            for (; i < n && h[i] >= '0' && h[i] <= '9' && d < 4; i++, d++) v = v * 10 + (h[i] - '0');
            if (!d || d > 3 || v > 255) return false;
            parts++;
            if (i == n) break;
            if (h[i] != '.' || ++i == n) return false;
        }
        return parts == 4;
    }
    static const char *const names[] = {"trotalink", "tapisbridge"};
    static const char *const doms[] = {"local", "lan", "home", "home.arpa", "internal", "localdomain"};
    for (size_t k = 0; k < sizeof names / sizeof names[0]; k++) {
        size_t l = strlen(names[k]);
        if (n < l || !host_eq(h, l, names[k])) continue;
        if (n == l) return true;
        if (h[l] != '.') continue;
        for (size_t j = 0; j < sizeof doms / sizeof doms[0]; j++)
            if (host_eq(h + l + 1, n - l - 1, doms[j])) return true;
    }
    return false;
}

static bool is_alpha(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

// Poids d'une langue en millièmes : « ;q=0.8 » → 800 ; absent ou illisible → 1000.
static int lang_weight(const char *p)
{
    for (; *p && *p != ','; p++) {
        if (*p != ';') continue;
        const char *q = p + 1;
        while (*q == ' ' || *q == '\t') q++;
        if (*q != 'q' && *q != 'Q') continue;
        for (q++; *q == ' ' || *q == '\t'; q++) {}
        if (*q != '=') continue;
        for (q++; *q == ' ' || *q == '\t'; q++) {}
        if (*q != '0') return 1000;
        int w = 0;
        if (q[1] == '.') {
            q += 2;
            for (int unit = 100; unit && *q >= '0' && *q <= '9'; unit /= 10, q++) w += (*q - '0') * unit;
        }
        return w;
    }
    return 1000;
}

int pa_lang(const char *hdr, const char *const codes[], int n)
{
    int best = -1, best_w = 0;
    for (const char *p = hdr; p && *p;) {
        while (*p == ',' || *p == ' ' || *p == '\t') p++;
        if (is_alpha(p[0]) && is_alpha(p[1]) && !is_alpha(p[2])) {
            for (int i = 0; i < n; i++) {
                if ((p[0] | 0x20) != codes[i][0] || (p[1] | 0x20) != codes[i][1]) continue;
                int w = lang_weight(p);
                if (w > best_w) {
                    best = i;
                    best_w = w;
                }
            }
        }
        while (*p && *p != ',') p++;
    }
    return best;
}
