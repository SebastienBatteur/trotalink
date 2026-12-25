#include <string.h>
#include <unity.h>
#include "netfilter.h"

void setUp(void) {}
void tearDown(void) {}

static const uint8_t PHONE[4] = {10, 0, 0, 5}, OTHER[4] = {10, 0, 0, 9}, SERVER[4] = {140, 82, 121, 4};
static uint8_t s_p[64];

static const uint8_t *pkt(const uint8_t src[4], uint8_t proto, uint16_t sport, uint16_t dport)
{
    memset(s_p, 0, sizeof s_p);
    s_p[0] = 0x45;
    s_p[9] = proto;
    memcpy(s_p + 12, src, 4);
    s_p[20] = (uint8_t)(sport >> 8);
    s_p[21] = (uint8_t)sport;
    s_p[22] = (uint8_t)(dport >> 8);
    s_p[23] = (uint8_t)dport;
    return s_p;
}

static void test_upload(void)
{
    nf_rule_t r = {{10, 0, 0, 5}, 50000, false};
    TEST_ASSERT_TRUE(nf_keep(&r, pkt(PHONE, 6, 50000, 80), 40));    // l'envoi lui-même
    TEST_ASSERT_FALSE(nf_keep(&r, pkt(PHONE, 6, 50001, 80), 40));   // autre onglet du même téléphone
    TEST_ASSERT_FALSE(nf_keep(&r, pkt(OTHER, 6, 50000, 80), 40));   // autre appareil, même port
    TEST_ASSERT_FALSE(nf_keep(&r, pkt(SERVER, 6, 443, 51000), 40));
    TEST_ASSERT_FALSE(nf_keep(&r, pkt(OTHER, 17, 5353, 5353), 40)); // mDNS
    TEST_ASSERT_FALSE(nf_keep(&r, pkt(OTHER, 17, 40000, 53), 40));  // DNS du portail captif
    TEST_ASSERT_TRUE(nf_keep(&r, pkt(OTHER, 17, 67, 68), 40));      // DHCP
    TEST_ASSERT_TRUE(nf_keep(&r, pkt(PHONE, 1, 0, 0), 40));         // ping de l'appareil
    TEST_ASSERT_FALSE(nf_keep(&r, pkt(OTHER, 1, 0, 0), 40));
    TEST_ASSERT_FALSE(nf_keep(&r, pkt(OTHER, 2, 0, 0), 40));        // IGMP
}

static void test_github(void)
{
    nf_rule_t r = {{10, 0, 0, 5}, 0, true};
    TEST_ASSERT_TRUE(nf_keep(&r, pkt(SERVER, 6, 443, 51000), 40));
    TEST_ASSERT_TRUE(nf_keep(&r, pkt(OTHER, 17, 53, 51000), 40));   // réponse DNS
    TEST_ASSERT_TRUE(nf_keep(&r, pkt(PHONE, 6, 50001, 80), 40));    // avancement
    TEST_ASSERT_FALSE(nf_keep(&r, pkt(OTHER, 6, 443, 80), 40));     // page d'un autre appareil
    TEST_ASSERT_TRUE(nf_keep(&r, pkt(PHONE, 17, 5353, 5353), 40));  // trotalink.local
    TEST_ASSERT_TRUE(nf_keep(&r, pkt(PHONE, 17, 40000, 53), 40));
    TEST_ASSERT_FALSE(nf_keep(&r, pkt(OTHER, 17, 5353, 5353), 40));
}

static void test_loopback(void)
{
    static const uint8_t LOOP[4] = {127, 0, 0, 1};
    nf_rule_t r = {{10, 0, 0, 5}, 0, true};
    uint8_t *p = (uint8_t *)pkt(LOOP, 17, 40000, 32768);
    TEST_ASSERT_FALSE(nf_keep(&r, p, 40));   // 127.0.0.1 en source seulement : paquet venu d'ailleurs
    memcpy(p + 16, LOOP, 4);
    TEST_ASSERT_TRUE(nf_keep(&r, p, 40));    // serveur web à lui-même
}

static void test_limits(void)
{
    nf_rule_t r = {{10, 0, 0, 5}, 50000, false};
    TEST_ASSERT_TRUE(nf_keep(&r, pkt(OTHER, 6, 1, 80), 12));   // trop court : lwIP le jette
    TEST_ASSERT_TRUE(nf_keep(&r, pkt(OTHER, 6, 1, 80), 22));   // ports absents
    uint8_t *p = (uint8_t *)pkt(OTHER, 6, 1, 80);
    p[7] = 10;   // suite d'un paquet coupé
    TEST_ASSERT_FALSE(nf_keep(&r, p, 40));
    // En-tête avec options (24 octets) : les ports sont 4 octets plus loin.
    p = (uint8_t *)pkt(PHONE, 6, 0, 0);
    p[0] = 0x46;
    p[24] = 50000 >> 8;
    p[25] = 50000 & 0xFF;
    p[27] = 80;
    TEST_ASSERT_TRUE(nf_keep(&r, p, 44));
    p[25]++;
    TEST_ASSERT_FALSE(nf_keep(&r, p, 44));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_upload);
    RUN_TEST(test_github);
    RUN_TEST(test_loopback);
    RUN_TEST(test_limits);
    return UNITY_END();
}
