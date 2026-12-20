#include <stdio.h>
#include <string.h>
#include <unity.h>
#include "pageauth.h"
#include "sha256.h"
#include "watchstep.h"

void setUp(void) {}
void tearDown(void) {}

static void hex(const uint8_t *b, size_t n, char *out)
{
    for (size_t i = 0; i < n; i++) sprintf(out + 2 * i, "%02x", b[i]);
}

static void test_sha256_vectors(void)
{
    uint8_t d[32];
    char h[65];
    tl_sha256("abc", 3, d);
    hex(d, 32, h);
    TEST_ASSERT_EQUAL_STRING("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", h);
    tl_sha256("", 0, d);
    hex(d, 32, h);
    TEST_ASSERT_EQUAL_STRING("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", h);
    const char *m = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";   // 448 bits : 2 blocs
    tl_sha256(m, strlen(m), d);
    hex(d, 32, h);
    TEST_ASSERT_EQUAL_STRING("248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", h);
}

static void test_sha256_incremental(void)
{
    uint8_t a[32], b[32];
    static uint8_t big[1000];
    for (int i = 0; i < 1000; i++) big[i] = (uint8_t)(i * 31);
    tl_sha256(big, sizeof big, a);
    tl_sha256_t c;
    tl_sha256_init(&c);
    for (int i = 0; i < 1000; i += 7) tl_sha256_update(&c, big + i, i + 7 <= 1000 ? 7 : 1000 - i);
    tl_sha256_final(&c, b);
    TEST_ASSERT_EQUAL_MEMORY(a, b, 32);
}

static void test_hmac_rfc4231(void)
{
    uint8_t d[32];
    char h[65];
    uint8_t k1[20];
    memset(k1, 0x0b, sizeof k1);
    tl_hmac_sha256(k1, sizeof k1, "Hi There", 8, d);   // RFC 4231, cas 1
    hex(d, 32, h);
    TEST_ASSERT_EQUAL_STRING("b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7", h);
    tl_hmac_sha256((const uint8_t *)"Jefe", 4, "what do ya want for nothing?", 28, d);   // cas 2
    hex(d, 32, h);
    TEST_ASSERT_EQUAL_STRING("5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843", h);
    uint8_t k6[131];
    memset(k6, 0xaa, sizeof k6);   // clé plus longue qu'un bloc (cas 6)
    const char *m6 = "Test Using Larger Than Block-Size Key - Hash Key First";
    tl_hmac_sha256(k6, sizeof k6, m6, strlen(m6), d);
    hex(d, 32, h);
    TEST_ASSERT_EQUAL_STRING("60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54", h);
}

// Réponse au défi de la liaison montre → relais (valeur calculée par Python hmac).
static void test_watch_auth_tag(void)
{
    uint8_t nonce[WS_NONCE_LEN] = {1, 2, 3, 4, 5, 6, 7, 8}, tag[WS_TAG_LEN];
    char h[2 * WS_TAG_LEN + 1];
    ws_auth_tag("tapis42", nonce, tag);
    hex(tag, WS_TAG_LEN, h);
    TEST_ASSERT_EQUAL_STRING("015ea5953c39df1c", h);
}

// Message d'identification 'I' (spécification d'essai, § 5.2). Vecteur commun avec le test
// Connect IQ (garmin/stepfield/source/AuthTest.mc) : pièce B4313, firmware 19.15,
// uniqueIdentifier « tapis-uid-test » (valeurs calculées par Python hashlib).
static void test_watch_ident(void)
{
    static const char *EXPECT = "490142343331337b073402ccec92f5035200000f";
    ws_ident_t m;
    memset(&m, 0, sizeof m);
    memcpy(m.part, "B4313", 6);
    m.fw = 1915;
    uint8_t d[32];
    tl_sha256("tapis-uid-test", 14, d);
    memcpy(m.hash, d, WS_IDENT_HASH_LEN);
    uint8_t b[WS_LEN];
    char h[2 * WS_LEN + 1];
    ws_ident_encode(&m, b);
    hex(b, WS_LEN, h);
    TEST_ASSERT_EQUAL_STRING(EXPECT, h);

    ws_ident_t r;
    TEST_ASSERT_TRUE(ws_ident_decode(b, WS_LEN, &r));
    TEST_ASSERT_EQUAL_STRING("B4313", r.part);
    TEST_ASSERT_EQUAL_UINT16(1915, r.fw);
    TEST_ASSERT_EQUAL_MEMORY(m.hash, r.hash, WS_IDENT_HASH_LEN);
    TEST_ASSERT_TRUE(ws_ident_has_hash(&r));
    char s[13];
    ws_ident_part(&r, s);
    TEST_ASSERT_EQUAL_STRING("006-B4313-00", s);
    ws_ident_fw(&r, s);
    TEST_ASSERT_EQUAL_STRING("19.15", s);
    r.fw = 905;
    ws_ident_fw(&r, s);
    TEST_ASSERT_EQUAL_STRING("9.05", s);

    // Refus : CRC, longueur, octets réservés, caractère hors [0-9A-Z], autre message.
    b[3] ^= 1;
    TEST_ASSERT_FALSE(ws_ident_decode(b, WS_LEN, &r));
    b[3] ^= 1;
    TEST_ASSERT_FALSE(ws_ident_decode(b, WS_LEN - 1, &r));
    b[17] = 1;
    b[19] = ws_crc8(b, 19);
    TEST_ASSERT_FALSE(ws_ident_decode(b, WS_LEN, &r));
    b[17] = 0;
    b[2] = 'b';
    b[19] = ws_crc8(b, 19);
    TEST_ASSERT_FALSE(ws_ident_decode(b, WS_LEN, &r));
    b[2] = 'B';
    b[0] = WS_MAGIC;
    b[19] = ws_crc8(b, 19);
    TEST_ASSERT_FALSE(ws_ident_decode(b, WS_LEN, &r));

    // Pièce inconnue (« 00000 ») et montre sans empreinte.
    memset(&m, 0, sizeof m);
    ws_ident_encode(&m, b);
    TEST_ASSERT_TRUE(ws_ident_decode(b, WS_LEN, &r));
    TEST_ASSERT_EQUAL_STRING("", r.part);
    TEST_ASSERT_FALSE(ws_ident_has_hash(&r));
    ws_ident_part(&r, s);
    TEST_ASSERT_EQUAL_STRING("", s);
    ws_ident_fw(&r, s);
    TEST_ASSERT_EQUAL_STRING("", s);
}

// Connexion de la page par défi-réponse (pageauth.h). Vecteur commun avec la page
// (relay/src/web/tlauth.js, vérifié par tools/test_tlauth.html), valeurs calculées par Python hmac :
// sel 00…0f, code « tapis42 », nonce 10…1f, sel neuf 20…2f, nouveau code « nouveau-code ».
static void test_page_auth(void)
{
    uint8_t salt[16], nonce[16], nsalt[16], h[32], hn[32], r[32], enc[32], mac[32], back[32];
    char x[65];
    for (int i = 0; i < 16; i++) {
        salt[i] = (uint8_t)i;
        nonce[i] = (uint8_t)(16 + i);
        nsalt[i] = (uint8_t)(32 + i);
    }
    pa_derive(salt, "tapis42", h);
    hex(h, 32, x);
    TEST_ASSERT_EQUAL_STRING("de9840fd7f220936aca576aca549d0fcb03535d06a245bf8ded246bdfda22a82", x);
    pa_login_resp(h, nonce, r);
    hex(r, 32, x);
    TEST_ASSERT_EQUAL_STRING("8a4e0408f0d82bb274dadf4f5f57d336debfb20f3f9cd55cf1aa82b4826cc619", x);
    pa_derive(nsalt, "nouveau-code", hn);
    hex(hn, 32, x);
    TEST_ASSERT_EQUAL_STRING("b98b313239b48b295d561c1645d102b2fc184366018df778941f14dec8104841", x);
    pa_change_seal(h, nonce, hn, enc, mac);
    hex(enc, 32, x);
    TEST_ASSERT_EQUAL_STRING("7787de1dc93e6a1c78b8a5c44966be1382daec0ea95a533486b2d9312566171d", x);
    hex(mac, 32, x);
    TEST_ASSERT_EQUAL_STRING("5bfab29bcec2faed6c70c46bb2a1ac5a2491c9fe1a1ad1ed302447f2800239a1", x);
    TEST_ASSERT_TRUE(pa_change_open(h, nonce, enc, mac, back));
    TEST_ASSERT_EQUAL_MEMORY(hn, back, 32);

    // Ancien code faux, message modifié, autre nonce : refusés.
    uint8_t wrong[32];
    pa_derive(salt, "tapis43", wrong);
    TEST_ASSERT_FALSE(pa_change_open(wrong, nonce, enc, mac, back));
    enc[0] ^= 1;
    TEST_ASSERT_FALSE(pa_change_open(h, nonce, enc, mac, back));
    enc[0] ^= 1;
    nonce[0] ^= 1;
    TEST_ASSERT_FALSE(pa_change_open(h, nonce, enc, mac, back));

    // Hexadécimal : longueur exacte, caractères valides.
    uint8_t b[2];
    TEST_ASSERT_TRUE(pa_from_hex("0aFf", b, 2));
    TEST_ASSERT_EQUAL_UINT8(0xFF, b[1]);
    TEST_ASSERT_FALSE(pa_from_hex("0aF", b, 2));
    TEST_ASSERT_FALSE(pa_from_hex("0aFf0", b, 2));
    TEST_ASSERT_FALSE(pa_from_hex("0g00", b, 2));
    TEST_ASSERT_FALSE(pa_from_hex(NULL, b, 2));
}

// Appareil et commandes signées (pageauth.h), même vecteur que tools/test_tlauth.html : H de
// « tapis42 » ci-dessus, nonce 10…1f, appareil 0102030405060708.
static void test_page_requests(void)
{
    uint8_t salt[16], nonce[16], h[32], k[32], mac[32];
    const uint8_t id[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    char x[200];
    for (int i = 0; i < 16; i++) {
        salt[i] = (uint8_t)i;
        nonce[i] = (uint8_t)(16 + i);
    }
    pa_derive(salt, "tapis42", h);
    pa_dev_key(h, nonce, id, k);
    hex(k, 32, x);
    TEST_ASSERT_EQUAL_STRING("aa435dd5072899f8845919229ead5cc9082c3e2106ab542f802d1df64a0f9a24", x);

    uint8_t d[32];
    const char *body = "limit=600&open=400";
    tl_sha256(body, strlen(body), d);
    char bh[65];
    hex(d, 32, bh);
    TEST_ASSERT_EQUAL_STRING("ebf974f109e6cca5c0a4921d4ebc9ae43fda8a82f2e8f1e41d11770af1597528", bh);
    TEST_ASSERT_TRUE(pa_req_mac(k, "POST", "/api/settings", "1765900000123", bh, mac));
    hex(mac, 32, x);
    TEST_ASSERT_EQUAL_STRING("09573bb93b99c5f9690d0fb1dc06edce6cae2c62ce46f9c54713cbc9640a33e0", x);
    TEST_ASSERT_TRUE(pa_req_mac(k, "GET", "/api/follow?on=1", "42", "-", mac));
    hex(mac, 32, x);
    TEST_ASSERT_EQUAL_STRING("87ed4ffa73bc6b1b74de80882286c77a3c7a0196b4c3af6e90f86a7d588a9214", x);
    char longuri[PA_MAX_URI + 2];
    memset(longuri, 'a', sizeof longuri - 1);
    longuri[sizeof longuri - 1] = 0;
    TEST_ASSERT_FALSE(pa_req_mac(k, "GET", longuri, "42", "-", mac));

    // Champ secret : 48 octets (deux blocs du flot), chiffré puis déchiffré.
    const char *pw = "mot-de-passe-wifi-tres-long-de-plus-de-32-octets";
    uint8_t buf[64];
    int n = (int)strlen(pw);
    memcpy(buf, pw, (size_t)n);
    pa_xor(k, "1765900000123", "pass", buf, n);
    hex(buf, n, x);
    TEST_ASSERT_EQUAL_STRING("40cb950f5c489ea502cebf6f10eb5a83816da8902161394e52f78e791e987249a6a125a483a333f4b9eaf157ff4e18f7", x);
    pa_xor(k, "1765900000123", "pass", buf, n);
    TEST_ASSERT_EQUAL_MEMORY(pw, buf, (size_t)n);

    uint64_t c;
    TEST_ASSERT_TRUE(pa_parse_ctr("1765900000123", &c));
    TEST_ASSERT_TRUE(c == 1765900000123ULL);
    TEST_ASSERT_FALSE(pa_parse_ctr("", &c));
    TEST_ASSERT_FALSE(pa_parse_ctr("-1", &c));
    TEST_ASSERT_FALSE(pa_parse_ctr("12a", &c));
    TEST_ASSERT_FALSE(pa_parse_ctr("12345678901234567890", &c));   // 20 chiffres
    TEST_ASSERT_FALSE(pa_parse_ctr(NULL, &c));
}

static void test_ct_equal(void)
{
    uint8_t a[4] = {1, 2, 3, 4}, b[4] = {1, 2, 3, 4};
    TEST_ASSERT_TRUE(tl_ct_equal(a, b, 4));
    b[3] = 5;
    TEST_ASSERT_FALSE(tl_ct_equal(a, b, 4));
}

static void test_host(void)
{
    static const char *const yes[] = {"192.168.4.1", "10.12.1.96:80", "trotalink.local", "TROTALINK.local:80", "trotalink",
                                      "trotalink.local.", "tapisbridge.lan", "trotalink.home.arpa"};
    static const char *const no[] = {"", "trotalink.com", "trotalink.exemple.com", "trotalink-x.local", "trotalinkx", "tapisbridge.fr",
                                     "1.2.3.4.exemple.com", "1.2.3", "1.2.3.4.5", "1.2.3.456", "0x7f.1", "12evil.com", "1.2.3.4:80x",
                                     "trotalink.local.exemple.com", "trotalink.local:", "captive.apple.com", "1.2.3.", "."};
    for (size_t i = 0; i < sizeof yes / sizeof yes[0]; i++) TEST_ASSERT_TRUE_MESSAGE(pa_host_ok(yes[i]), yes[i]);
    for (size_t i = 0; i < sizeof no / sizeof no[0]; i++) TEST_ASSERT_FALSE_MESSAGE(pa_host_ok(no[i]), no[i]);
    TEST_ASSERT_FALSE(pa_host_ok(NULL));
}

static void test_accept_language(void)
{
    const char *const c[] = {"fr", "en", "nl", "de"};
    TEST_ASSERT_EQUAL_INT(2, pa_lang("nl-BE,nl;q=0.9,en;q=0.8", c, 4));
    TEST_ASSERT_EQUAL_INT(1, pa_lang("de;q=0,en;q=1", c, 4));
    TEST_ASSERT_EQUAL_INT(1, pa_lang("fr;q=0.2,en;q=1", c, 4));
    TEST_ASSERT_EQUAL_INT(3, pa_lang("es, DE ; q = 0.75 , fr;q=0.749", c, 4));
    TEST_ASSERT_EQUAL_INT(0, pa_lang("fr,en", c, 4));                  // à égalité : la première
    TEST_ASSERT_EQUAL_INT(-1, pa_lang("de;q=0.000, es, *;q=0.5", c, 4));
    TEST_ASSERT_EQUAL_INT(-1, pa_lang("den, e, f", c, 4));             // code de trois lettres, ou coupé
    TEST_ASSERT_EQUAL_INT(1, pa_lang("en;q=0.1,fr;q=0.", c, 4));   // poids coupé : 0
    TEST_ASSERT_EQUAL_INT(-1, pa_lang("", c, 4));
    TEST_ASSERT_EQUAL_INT(-1, pa_lang(NULL, c, 4));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_sha256_vectors);
    RUN_TEST(test_sha256_incremental);
    RUN_TEST(test_hmac_rfc4231);
    RUN_TEST(test_ct_equal);
    RUN_TEST(test_watch_auth_tag);
    RUN_TEST(test_watch_ident);
    RUN_TEST(test_page_auth);
    RUN_TEST(test_page_requests);
    RUN_TEST(test_host);
    RUN_TEST(test_accept_language);
    return UNITY_END();
}
