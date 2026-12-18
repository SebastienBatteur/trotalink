#include <unity.h>
#include "footpod.h"

void setUp(void) {}
void tearDown(void) {}

static void run(footpod_model_t *m, uint32_t *t, uint32_t until, uint16_t speed)
{
    while (*t < until) {
        *t += 250;
        fp_on_treadmill_speed(m, *t, speed);   // le tapis envoie 4 fois par seconde
    }
}

static void test_ramp_4_to_12(void)
{
    footpod_model_t m;
    fp_init(&m);
    uint32_t t = 0;
    fp_tick(&m, t);
    run(&m, &t, 30000, 400);
    TEST_ASSERT_EQUAL_UINT16(400, fp_speed_cs(&m));
    run(&m, &t, 39000, 1200);   // rampe depuis 30,25 s : 4 + 0,45*8,75 = 7,94
    TEST_ASSERT_UINT16_WITHIN(5, 794, fp_speed_cs(&m));
    run(&m, &t, 49000, 1200);   // 8 km/h d'écart : 17,8 s
    TEST_ASSERT_EQUAL_UINT16(1200, fp_speed_cs(&m));
}

static void test_distance_constant_speed(void)
{
    footpod_model_t m;
    fp_init(&m);
    uint32_t t = 0;
    fp_tick(&m, t);
    m.est_cs = 1200;   // déjà à 12 km/h
    run(&m, &t, 60000, 1200);
    TEST_ASSERT_UINT32_WITHIN(5, 2000, fp_distance_dm(&m));   // 200 m
}

static void test_timeout_zero(void)
{
    footpod_model_t m;
    fp_init(&m);
    uint32_t t = 0;
    fp_tick(&m, t);
    m.est_cs = 1000;
    fp_on_treadmill_speed(&m, 100, 1000);
    fp_tick(&m, 1500);
    TEST_ASSERT_EQUAL_UINT16(1000, fp_speed_cs(&m));
    fp_tick(&m, 2200);
    TEST_ASSERT_EQUAL_UINT16(0, fp_speed_cs(&m));
}

static void test_cadence(void)
{
    TEST_ASSERT_EQUAL_UINT8(0, fp_cadence_spm(0));
    TEST_ASSERT_UINT8_WITHIN(1, 104, fp_cadence_spm(400));
    TEST_ASSERT_UINT8_WITHIN(1, 180, fp_cadence_spm(1200));
}

static void test_encode_rsc(void)
{
    uint8_t b[8];
    TEST_ASSERT_EQUAL(8, fp_encode_rsc(b, 1200, 180, 12345));
    TEST_ASSERT_EQUAL_HEX8(0x06, b[0]);
    uint16_t v = (uint16_t)(b[1] | (b[2] << 8));
    TEST_ASSERT_EQUAL_UINT16(853, v);               // 12 km/h = 3,333 m/s * 256
    TEST_ASSERT_EQUAL_UINT8(90, b[3]);              // cadence par jambe
    TEST_ASSERT_EQUAL_UINT32(12345, (uint32_t)(b[4] | (b[5] << 8) | (b[6] << 16) | ((uint32_t)b[7] << 24)));
    fp_encode_rsc(b, 400, 104, 0);
    TEST_ASSERT_EQUAL_HEX8(0x02, b[0]);             // marche
}

// Deux tâches lisent l'heure : l'une peut appeler avec 1 ms de retard. La vitesse ne retombe pas à 0.
static void test_clock_one_ms_back(void)
{
    footpod_model_t m;
    fp_init(&m);
    uint32_t t = 0;
    fp_tick(&m, t);
    m.est_cs = 1000;
    run(&m, &t, 5000, 1000);
    uint32_t d = fp_distance_dm(&m);
    fp_on_treadmill_speed(&m, t + 101, 1000);
    fp_tick(&m, t + 100);
    TEST_ASSERT_EQUAL_UINT16(1000, fp_speed_cs(&m));
    TEST_ASSERT_UINT32_WITHIN(4, d, fp_distance_dm(&m));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_ramp_4_to_12);
    RUN_TEST(test_distance_constant_speed);
    RUN_TEST(test_timeout_zero);
    RUN_TEST(test_cadence);
    RUN_TEST(test_encode_rsc);
    RUN_TEST(test_clock_one_ms_back);
    return UNITY_END();
}
