#include <unity.h>
#include "hrreg.h"

void setUp(void) {}
void tearDown(void) {}

// Simule une FC constante, 1 mesure par seconde, jusqu'à `until`.
static uint16_t feed(hrreg_t *r, uint32_t *t, uint32_t until, uint8_t bpm)
{
    uint16_t v = r->speed_cs;
    while (*t < until) {
        *t += 1000;
        hrreg_on_hr(r, bpm, *t);
        v = hrreg_tick(r, *t);
    }
    return v;
}

static hrreg_t start(uint32_t t)
{
    hrreg_t r;
    hrreg_params_t p = {135, 950, 800, 1150};
    hrreg_start(&r, &p, t);
    return r;
}

static void test_hold_then_correct(void)
{
    uint32_t t = 1000;
    hrreg_t r = start(t);
    TEST_ASSERT_EQUAL_UINT16(950, feed(&r, &t, 1000 + 89000, 110));   // maintien 90 s
    TEST_ASSERT_EQUAL_UINT16(990, feed(&r, &t, 1000 + 90000, 110));   // -25 bpm -> +0,4 max
    TEST_ASSERT_EQUAL_UINT16(990, feed(&r, &t, 1000 + 119000, 110));
    TEST_ASSERT_EQUAL_UINT16(1030, feed(&r, &t, 1000 + 120000, 110));
}

static void test_proportional_steps(void)
{
    uint32_t t = 0;
    hrreg_t r = start(t);
    TEST_ASSERT_EQUAL_UINT16(950, feed(&r, &t, 90000, 138));   // +3 : zone morte
    TEST_ASSERT_EQUAL_UINT16(940, feed(&r, &t, 120000, 139));  // +4 -> -0,1
    TEST_ASSERT_EQUAL_UINT16(920, feed(&r, &t, 150000, 141));  // +6 -> -0,2
    TEST_ASSERT_EQUAL_UINT16(890, feed(&r, &t, 180000, 144));  // +9 -> -0,3
}

static void test_bounds(void)
{
    uint32_t t = 0;
    hrreg_t r = start(t);
    feed(&r, &t, 600000, 175);
    TEST_ASSERT_EQUAL_UINT16(800, r.speed_cs);
    feed(&r, &t, 1200000, 90);
    TEST_ASSERT_EQUAL_UINT16(1150, r.speed_cs);
}

static void test_no_hr_holds_speed(void)
{
    uint32_t t = 0;
    hrreg_t r = start(t);
    while (t < 200000) {
        t += 1000;
        hrreg_on_hr(&r, 0, t);       // 0 = pas de mesure
        hrreg_tick(&r, t);
    }
    TEST_ASSERT_EQUAL_UINT16(950, r.speed_cs);
    // FC qui revient : il faut une période complète de mesures avant de corriger
    uint16_t v = feed(&r, &t, t + 20000, 100);
    TEST_ASSERT_EQUAL_UINT16(950, v);
}

static void test_stale_hr(void)
{
    uint32_t t = 0;
    hrreg_t r = start(t);
    feed(&r, &t, 80000, 100);
    t = 90000;                        // dernière mesure il y a 10 s
    TEST_ASSERT_EQUAL_UINT16(950, hrreg_tick(&r, t));
}

static hrreg_t start_learned(uint32_t t)
{
    hrreg_t r;
    hrreg_params_t p = {135, 1020, 400, 1800, HRL_RISE_MS, HRL_GENTLE_MS};
    hrreg_start(&r, &p, t);
    return r;
}

// Vitesse apprise, FC trop basse mais stable : 0,1 km/h au plus par période jusqu'à 10 min, puis comme avant.
static void test_gentle_rise(void)
{
    uint32_t t = 0;
    hrreg_t r = start_learned(t);
    TEST_ASSERT_EQUAL_UINT16(1020, feed(&r, &t, 179000, 120));
    TEST_ASSERT_EQUAL_UINT16(1030, feed(&r, &t, 180000, 120));   // -15 bpm : +0,4 sans la douceur
    TEST_ASSERT_EQUAL_UINT16(1040, feed(&r, &t, 210000, 120));
    TEST_ASSERT_EQUAL_UINT16(1160, feed(&r, &t, 570000, 120));
    TEST_ASSERT_EQUAL_UINT16(1200, feed(&r, &t, 600000, 120));   // 10 min : pas normal
}

// FC qui monte encore (2 bpm ou plus par période) : aucune hausse ; dès qu'elle ne monte plus, elle repart.
static void test_no_rise_while_climbing(void)
{
    uint32_t t = 0;
    hrreg_t r = start_learned(t);
    feed(&r, &t, 150000, 118);
    TEST_ASSERT_EQUAL_UINT16(1020, feed(&r, &t, 180000, 122));
    TEST_ASSERT_EQUAL_UINT16(1020, feed(&r, &t, 210000, 124));
    TEST_ASSERT_EQUAL_UINT16(1030, feed(&r, &t, 240000, 125));   // +1 bpm : ne monte plus vraiment
}

// Les baisses ne changent pas : dès 90 s, et au même pas.
static void test_gentle_keeps_falls(void)
{
    uint32_t t = 0;
    hrreg_t r = start_learned(t);
    TEST_ASSERT_EQUAL_UINT16(1020, feed(&r, &t, 89000, 147));
    TEST_ASSERT_EQUAL_UINT16(980, feed(&r, &t, 90000, 147));
    TEST_ASSERT_EQUAL_UINT16(940, feed(&r, &t, 120000, 147));
}

// FC coupée puis revenue pendant ces 10 min : une période de plus pour pouvoir comparer.
static void test_gentle_after_hr_gap(void)
{
    uint32_t t = 0;
    hrreg_t r = start_learned(t);
    feed(&r, &t, 180000, 120);
    feed(&r, &t, 210000, 0);
    TEST_ASSERT_EQUAL_UINT16(1030, r.speed_cs);
    TEST_ASSERT_EQUAL_UINT16(1030, feed(&r, &t, 240000, 120));
    TEST_ASSERT_EQUAL_UINT16(1040, feed(&r, &t, 270000, 120));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_hold_then_correct);
    RUN_TEST(test_proportional_steps);
    RUN_TEST(test_bounds);
    RUN_TEST(test_no_hr_holds_speed);
    RUN_TEST(test_stale_hr);
    RUN_TEST(test_gentle_rise);
    RUN_TEST(test_no_rise_while_climbing);
    RUN_TEST(test_gentle_keeps_falls);
    RUN_TEST(test_gentle_after_hr_gap);
    return UNITY_END();
}
