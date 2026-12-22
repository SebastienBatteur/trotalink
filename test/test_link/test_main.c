#include <string.h>
#include <unity.h>
#include "link.h"
#include "watchstep.h"

void setUp(void) {}
void tearDown(void) {}

static int feed(link_parser_t *p, const uint8_t *b, size_t n)
{
    int frames = 0;
    for (size_t i = 0; i < n; i++)
        if (link_parser_feed(p, b[i])) frames++;
    return frames;
}

static void test_roundtrip_with_garbage(void)
{
    uint8_t pl[24], f[64];
    for (int i = 0; i < 24; i++) pl[i] = (uint8_t)(i * 7);
    size_t n = link_encode(LINK_STEP, pl, sizeof pl, f, sizeof f);
    TEST_ASSERT_EQUAL(30, n);
    link_parser_t p;
    link_parser_init(&p);
    const uint8_t junk[] = {0x00, 0xA5, 0x13, 0xA5, 0xFF};   // démarrage de la carte
    TEST_ASSERT_EQUAL(0, feed(&p, junk, sizeof junk));
    TEST_ASSERT_EQUAL(1, feed(&p, f, n));
    TEST_ASSERT_EQUAL(LINK_STEP, p.type);
    TEST_ASSERT_EQUAL(24, p.len);
    TEST_ASSERT_EQUAL_MEMORY(pl, p.buf, 24);
}

static void test_corrupted_byte_loses_one_frame(void)
{
    uint8_t f1[16], f2[16];
    uint8_t a[2] = {1, 2}, b[2] = {3, 4};
    size_t n1 = link_encode(LINK_HELLO, a, 2, f1, sizeof f1);
    size_t n2 = link_encode(LINK_HELLO, b, 2, f2, sizeof f2);
    f1[5] ^= 0x10;
    link_parser_t p;
    link_parser_init(&p);
    TEST_ASSERT_EQUAL(0, feed(&p, f1, n1));
    TEST_ASSERT_EQUAL(1, feed(&p, f2, n2));
    TEST_ASSERT_EQUAL_UINT8(3, p.buf[0]);
    TEST_ASSERT_EQUAL_UINT32(1, p.frames_bad);
}

static void test_empty_payload(void)
{
    uint8_t f[8];
    size_t n = link_encode(LINK_PING, NULL, 0, f, sizeof f);
    TEST_ASSERT_EQUAL(6, n);
    link_parser_t p;
    link_parser_init(&p);
    TEST_ASSERT_EQUAL(1, feed(&p, f, n));
    TEST_ASSERT_EQUAL(LINK_PING, p.type);
}

static void test_crc_reference(void)
{
    // CRC-16/CCITT-FALSE de « 123456789 » = 0x29B1
    TEST_ASSERT_EQUAL_HEX16(0x29B1, link_crc16((const uint8_t *)"123456789", 9, 0xFFFF));
}

static void test_watchstep_roundtrip(void)
{
    ws_msg_t m, d;
    memset(&m, 0, sizeof m);
    m.seq = 7;
    m.workout_active = true;
    m.next_valid = true;
    m.timer = WS_TIMER_ON;
    m.index = 2;
    m.cur = (ws_step_t){WS_T_HR, WS_D_TIME, 120, 130, 300};
    m.next = (ws_step_t){WS_T_SPEED, WS_D_DISTANCE, 1000, 1091, 1000};
    uint8_t b[WS_LEN];
    ws_encode(&m, b);
    // Octets attendus (v3, 20 octets) : le champ Connect IQ doit produire exactement ceci.
    const uint8_t want[WS_LEN - 1] = {0x54, 0x03, 0x07, 0x33, 0x02, 0x12, 0x78, 0x00, 0x82, 0x00,
                                      0x2C, 0x01, 0x21, 0xE8, 0x03, 0x43, 0x04, 0xE8, 0x03};
    TEST_ASSERT_EQUAL(20, WS_LEN);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(want, b, WS_LEN - 1);
    TEST_ASSERT_EQUAL_HEX8(ws_crc8(want, WS_LEN - 1), b[WS_LEN - 1]);
    TEST_ASSERT_TRUE(ws_decode(b, WS_LEN, &d));
    TEST_ASSERT_EQUAL_UINT8(WS_TIMER_ON, d.timer);
    TEST_ASSERT_EQUAL_UINT8(2, d.index);
    TEST_ASSERT_EQUAL_UINT8(WS_D_DISTANCE, d.next.dur_type);
    TEST_ASSERT_EQUAL_UINT8(7, d.seq);
    TEST_ASSERT_TRUE(d.workout_active && d.next_valid);
    TEST_ASSERT_EQUAL_UINT16(130, d.cur.hi);
    TEST_ASSERT_EQUAL_UINT16(1000, d.next.dur);
    TEST_ASSERT_EQUAL_UINT16(1046, ws_speed_mid(&d.next));
    TEST_ASSERT_EQUAL_UINT8(125, ws_hr_mid(&d.cur));
    b[9] ^= 1;
    TEST_ASSERT_FALSE(ws_decode(b, WS_LEN, &d));      // CRC faux
    TEST_ASSERT_FALSE(ws_decode(b, WS_LEN - 1, &d));
}

// État du boîtier lu par le champ : vecteur commun avec le champ Connect IQ (StepLink.mc, statusOk).
static void test_watch_status(void)
{
    uint8_t b[WS_STATUS_LEN];
    ws_status_encode(WS_ST_VALID | WS_ST_TM_READY | WS_ST_WATCH, b);
    const uint8_t want[WS_STATUS_LEN] = {0x53, 0x01, 0x0B, 0xBD};
    TEST_ASSERT_EQUAL_HEX8_ARRAY(want, b, WS_STATUS_LEN);
}

// Découpe un message en morceaux comme le fait uartlink_send_msg.
static int split(uint8_t kind, uint8_t id, const uint8_t *d, size_t n, uint8_t parts[][LINK_MAX_PAYLOAD], size_t *lens)
{
    int k = 0;
    size_t off = 0;
    do {
        size_t c = n - off > LINK_MSG_DATA ? LINK_MSG_DATA : n - off;
        parts[k][0] = kind;
        parts[k][1] = id;
        parts[k][2] = (uint8_t)k;
        parts[k][3] = off + c >= n ? 1 : 0;
        memcpy(parts[k] + LINK_MSG_HDR, d + off, c);
        lens[k] = c + LINK_MSG_HDR;
        off += c;
        k++;
    } while (off < n);
    return k;
}

static void test_msg_reassembly(void)
{
    static uint8_t data[1200], parts[8][LINK_MAX_PAYLOAD], buf[2048];
    size_t lens[8];
    for (size_t i = 0; i < sizeof data; i++) data[i] = (uint8_t)(i * 7);
    int k = split(MSG_STATE, 9, data, sizeof data, parts, lens);
    TEST_ASSERT_EQUAL(5, k);
    link_msg_rx_t r;
    link_msg_init(&r, buf, sizeof buf);
    for (int i = 0; i < k - 1; i++) TEST_ASSERT_FALSE(link_msg_feed(&r, parts[i], lens[i]));
    TEST_ASSERT_TRUE(link_msg_feed(&r, parts[k - 1], lens[k - 1]));
    TEST_ASSERT_EQUAL(MSG_STATE, r.kind);
    TEST_ASSERT_EQUAL(9, r.id);
    TEST_ASSERT_EQUAL(sizeof data, r.len);
    TEST_ASSERT_EQUAL_MEMORY(data, buf, sizeof data);
}

static void test_msg_missing_part_and_overflow(void)
{
    static uint8_t data[600], parts[8][LINK_MAX_PAYLOAD], buf[700];
    size_t lens[8];
    memset(data, 'a', sizeof data);
    int k = split(MSG_CALL, 1, data, sizeof data, parts, lens);
    link_msg_rx_t r;
    link_msg_init(&r, buf, sizeof buf);
    // morceau 1 perdu : le message est abandonné, le suivant passe
    TEST_ASSERT_FALSE(link_msg_feed(&r, parts[0], lens[0]));
    TEST_ASSERT_FALSE(link_msg_feed(&r, parts[2], lens[2]));
    for (int i = 0; i < k - 1; i++) link_msg_feed(&r, parts[i], lens[i]);
    TEST_ASSERT_TRUE(link_msg_feed(&r, parts[k - 1], lens[k - 1]));
    // message plus grand que le tampon : refusé sans débordement
    link_msg_init(&r, buf, 300);
    bool done = false;
    for (int i = 0; i < k; i++) done |= link_msg_feed(&r, parts[i], lens[i]);
    TEST_ASSERT_FALSE(done);
}

static void test_zone_mid(void)
{
    ws_step_t z = {WS_T_HR, WS_D_TIME, 110, 128, 60};
    TEST_ASSERT_EQUAL_UINT8(119, ws_hr_mid(&z));
    ws_step_t one = {WS_T_SPEED, WS_D_TIME, 600, 0, 60};
    TEST_ASSERT_EQUAL_UINT16(600, ws_speed_mid(&one));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_watch_status);
    RUN_TEST(test_roundtrip_with_garbage);
    RUN_TEST(test_corrupted_byte_loses_one_frame);
    RUN_TEST(test_empty_payload);
    RUN_TEST(test_crc_reference);
    RUN_TEST(test_watchstep_roundtrip);
    RUN_TEST(test_zone_mid);
    RUN_TEST(test_msg_reassembly);
    RUN_TEST(test_msg_missing_part_and_overflow);
    return UNITY_END();
}
