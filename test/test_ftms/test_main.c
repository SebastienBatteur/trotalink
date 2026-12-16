#include <unity.h>
#include "ftms.h"

void setUp(void) {}
void tearDown(void) {}

static void test_speed_only(void)
{
    const uint8_t m[] = {0x00, 0x00, 0x90, 0x01};   // 4,00 km/h
    ftms_treadmill_data_t d;
    TEST_ASSERT_TRUE(ftms_decode_treadmill_data(m, sizeof m, &d));
    TEST_ASSERT_TRUE(d.has_speed);
    TEST_ASSERT_EQUAL_UINT16(400, d.speed_cs);
    TEST_ASSERT_FALSE(d.has_distance);
}

static void test_speed_distance_hr(void)
{
    // flags : distance (b2) + FC (b8)
    const uint8_t m[] = {0x04, 0x01, 0xB0, 0x04, 0x64, 0x00, 0x00, 0x00};
    ftms_treadmill_data_t d;
    TEST_ASSERT_TRUE(ftms_decode_treadmill_data(m, sizeof m, &d));
    TEST_ASSERT_EQUAL_UINT16(1200, d.speed_cs);
    TEST_ASSERT_EQUAL_UINT32(100, d.distance_m);
    TEST_ASSERT_TRUE(d.has_hr);
    TEST_ASSERT_EQUAL_UINT8(0, d.hr_bpm);
}

static void test_more_data_bit_means_no_speed(void)
{
    const uint8_t m[] = {0x05, 0x00, 0x10, 0x27, 0x00};   // b0 + distance
    ftms_treadmill_data_t d;
    TEST_ASSERT_TRUE(ftms_decode_treadmill_data(m, sizeof m, &d));
    TEST_ASSERT_FALSE(d.has_speed);
    TEST_ASSERT_EQUAL_UINT32(10000, d.distance_m);
}

static void test_length_mismatch_rejected(void)
{
    const uint8_t m[] = {0x04, 0x00, 0x90, 0x01, 0x64, 0x00};   // distance tronquée
    ftms_treadmill_data_t d;
    TEST_ASSERT_FALSE(ftms_decode_treadmill_data(m, sizeof m, &d));
    const uint8_t m2[] = {0x00, 0x00, 0x90, 0x01, 0x00};        // octet en trop
    TEST_ASSERT_FALSE(ftms_decode_treadmill_data(m2, sizeof m2, &d));
    const uint8_t m3[] = {0x00, 0x20, 0x90, 0x01};              // bit réservé
    TEST_ASSERT_FALSE(ftms_decode_treadmill_data(m3, sizeof m3, &d));
}

static void test_all_fields(void)
{
    // tous les champs b1..b12 (b0 à 0) : 2+2+2+3+4+4+2+2+5+1+1+2+2+4 = 36 octets
    uint8_t m[36] = {0xFE, 0x1F};
    m[2] = 0x2C; m[3] = 0x01;                // vitesse 3,00
    ftms_treadmill_data_t d;
    TEST_ASSERT_TRUE(ftms_decode_treadmill_data(m, sizeof m, &d));
    TEST_ASSERT_TRUE(d.has_force_power && d.has_remaining && d.has_incline);
    TEST_ASSERT_EQUAL_UINT16(300, d.speed_cs);
}

static void test_speed_range(void)
{
    const uint8_t m[] = {0x64, 0x00, 0x08, 0x07, 0x0A, 0x00};
    ftms_speed_range_t r;
    TEST_ASSERT_TRUE(ftms_decode_speed_range(m, sizeof m, &r));
    TEST_ASSERT_EQUAL_UINT16(100, r.min_cs);
    TEST_ASSERT_EQUAL_UINT16(1800, r.max_cs);
    TEST_ASSERT_EQUAL_UINT16(10, r.step_cs);
}

static void test_commands(void)
{
    uint8_t b[4];
    TEST_ASSERT_EQUAL(1, ftms_cmd_request_control(b));
    TEST_ASSERT_EQUAL_HEX8(0x00, b[0]);
    TEST_ASSERT_EQUAL(3, ftms_cmd_set_speed(b, 1030));
    TEST_ASSERT_EQUAL_HEX8(0x02, b[0]);
    TEST_ASSERT_EQUAL_HEX8(0x06, b[1]);
    TEST_ASSERT_EQUAL_HEX8(0x04, b[2]);
    TEST_ASSERT_EQUAL(2, ftms_cmd_stop_pause(b, FTMS_PAUSE));
    TEST_ASSERT_EQUAL_HEX8(0x08, b[0]);
    TEST_ASSERT_EQUAL_HEX8(0x02, b[1]);
    TEST_ASSERT_EQUAL(1, ftms_cmd_start(b));
    TEST_ASSERT_EQUAL_HEX8(0x07, b[0]);
    TEST_ASSERT_EQUAL(3, ftms_cmd_set_incline(b, -5));
    TEST_ASSERT_EQUAL_HEX8(0xFB, b[1]);
    TEST_ASSERT_EQUAL_HEX8(0xFF, b[2]);
}

static void test_status_and_response(void)
{
    ftms_status_t s;
    const uint8_t st[] = {0x05, 0x20, 0x03};
    TEST_ASSERT_TRUE(ftms_decode_status(st, sizeof st, &s));
    TEST_ASSERT_EQUAL_HEX8(0x05, s.op);
    TEST_ASSERT_EQUAL_INT32(800, s.value);
    const uint8_t st2[] = {0x02, 0x01};
    TEST_ASSERT_TRUE(ftms_decode_status(st2, sizeof st2, &s));
    TEST_ASSERT_EQUAL_INT32(1, s.value);
    const uint8_t bad[] = {0x05, 0x20};
    TEST_ASSERT_FALSE(ftms_decode_status(bad, sizeof bad, &s));

    ftms_cp_response_t r;
    const uint8_t rsp[] = {0x80, 0x02, 0x01};
    TEST_ASSERT_TRUE(ftms_decode_cp_response(rsp, sizeof rsp, &r));
    TEST_ASSERT_EQUAL_HEX8(0x02, r.request_op);
    TEST_ASSERT_EQUAL(FTMS_RES_SUCCESS, r.result);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_speed_only);
    RUN_TEST(test_speed_distance_hr);
    RUN_TEST(test_more_data_bit_means_no_speed);
    RUN_TEST(test_length_mismatch_rejected);
    RUN_TEST(test_all_fields);
    RUN_TEST(test_speed_range);
    RUN_TEST(test_commands);
    RUN_TEST(test_status_and_response);
    return UNITY_END();
}
