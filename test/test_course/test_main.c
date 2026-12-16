#include <stdio.h>
#include <string.h>
#include <unity.h>
#include "course.h"

void setUp(void) {}
void tearDown(void) {}

static course_t c;

// Profil de 10 tronçons de 100 m : plat, montée 4 %, descente -3 %, plat.
static void load_basic(void)
{
    crs_init(&c, NULL);
    crs_profile_t p;
    char err[40];
    // 00 00 28 28 28 e2 e2 00 00 00  (0x28 = 40 = 4 % ; 0xe2 = -30)
    TEST_ASSERT_TRUE(crs_parse("name=x&step=100&g=00002828" "28e2e2000000&z=1", &p, err, sizeof err));
    TEST_ASSERT_EQUAL_UINT16(10, p.n);
    TEST_ASSERT_EQUAL_INT8(40, p.g[2]);
    TEST_ASSERT_EQUAL_INT8(-30, p.g[5]);
    crs_load(&c, &p, 0);
}

static void test_parse_errors(void)
{
    crs_profile_t p;
    char err[40];
    TEST_ASSERT_FALSE(crs_parse("step=100", &p, err, sizeof err));
    TEST_ASSERT_FALSE(crs_parse("step=100&g=0", &p, err, sizeof err));
    TEST_ASSERT_FALSE(crs_parse("step=100&g=zz", &p, err, sizeof err));
    TEST_ASSERT_FALSE(crs_parse("step=1&g=00", &p, err, sizeof err));
    TEST_ASSERT_FALSE(crs_parse("gstep=10&g=00", &p, err, sizeof err));
}

static void test_follow_profile(void)
{
    load_basic();
    crs_out_t o;
    uint32_t t = 10000;
    crs_tick(&c, 50, 1000, true, true, t, &o);   // plat : 0 %, envoyé une fois
    TEST_ASSERT_TRUE(o.cmd);
    TEST_ASSERT_EQUAL_INT16(0, o.incline_dp);
    crs_note_sent(&c, 0, t);
    crs_tick(&c, 60, 1000, true, true, t += 6000, &o);
    TEST_ASSERT_FALSE(o.cmd);
    // 190 m à 10 km/h : avance de 11 m → tronçon 2 (4 %)
    crs_tick(&c, 190, 1000, true, true, t += 6000, &o);
    TEST_ASSERT_TRUE(o.cmd);
    TEST_ASSERT_EQUAL_INT16(40, o.incline_dp);
    crs_note_sent(&c, 40, t);
    // descente : 0 % (pas de pente négative sans plage connue)
    crs_tick(&c, 520, 1000, true, true, t += 6000, &o);
    TEST_ASSERT_TRUE(o.cmd);
    TEST_ASSERT_EQUAL_INT16(0, o.incline_dp);
    crs_note_sent(&c, 0, t);
    // plage connue avec négatif : -3 %
    crs_set_range(&c, -30, 150, 5);
    crs_tick(&c, 530, 1000, true, true, t += 6000, &o);
    TEST_ASSERT_TRUE(o.cmd);
    TEST_ASSERT_EQUAL_INT16(-30, o.incline_dp);
    crs_note_sent(&c, -30, t);
    // fin du parcours : retour à 0
    crs_tick(&c, 1005, 1000, true, true, t += 6000, &o);
    TEST_ASSERT_TRUE(o.cmd);
    TEST_ASSERT_EQUAL_INT16(0, o.incline_dp);
    TEST_ASSERT_TRUE(c.done);
}

static void test_limits_scale_and_gap(void)
{
    load_basic();
    crs_params_t par = c.par;
    par.max_dp = 30;   // 3 % max
    crs_set_params(&c, &par);
    crs_out_t o;
    uint32_t t = 10000;
    crs_tick(&c, 250, 1000, true, true, t, &o);
    TEST_ASSERT_TRUE(o.cmd);
    TEST_ASSERT_EQUAL_INT16(30, o.incline_dp);
    crs_note_sent(&c, 30, t);
    par.max_dp = 100;
    par.scale_pc = 50;   // moitié : 2 %
    crs_set_params(&c, &par);
    crs_tick(&c, 260, 1000, true, true, t + 1000, &o);   // moins de 5 s : rien
    TEST_ASSERT_FALSE(o.cmd);
    crs_tick(&c, 270, 1000, true, true, t + 5000, &o);
    TEST_ASSERT_TRUE(o.cmd);
    TEST_ASSERT_EQUAL_INT16(20, o.incline_dp);
    // tapis arrêté ou non commandable : rien
    crs_tick(&c, 270, 0, false, true, t + 20000, &o);
    TEST_ASSERT_FALSE(o.cmd);
}

static void test_hysteresis(void)
{
    crs_init(&c, NULL);
    crs_profile_t p;
    char err[40];
    // 2,7 % puis 2,3 % : tous deux arrondis à 2,5 % → une seule consigne
    TEST_ASSERT_TRUE(crs_parse("step=100&g=1b17", &p, err, sizeof err));
    crs_load(&c, &p, 0);
    crs_out_t o;
    crs_tick(&c, 10, 1000, true, true, 10000, &o);
    TEST_ASSERT_EQUAL_INT16(25, o.incline_dp);
    crs_note_sent(&c, 25, 10000);
    crs_tick(&c, 150, 1000, true, true, 20000, &o);
    TEST_ASSERT_FALSE(o.cmd);
}

static void test_console_suspends(void)
{
    load_basic();
    crs_out_t o;
    crs_tick(&c, 250, 1000, true, true, 10000, &o);
    crs_note_sent(&c, 40, 10000);
    TEST_ASSERT_FALSE(crs_on_status_incline(&c, 40, 10200));   // écho
    TEST_ASSERT_TRUE(crs_on_status_incline(&c, 60, 12000));    // geste console
    TEST_ASSERT_TRUE(c.suspended);
    crs_tick(&c, 520, 1000, true, true, 30000, &o);
    TEST_ASSERT_FALSE(o.cmd);
    crs_resume(&c);
    crs_tick(&c, 520, 1000, true, true, 31000, &o);
    TEST_ASSERT_TRUE(o.cmd);
    TEST_ASSERT_EQUAL_INT16(0, o.incline_dp);
}

static void test_position_and_reset(void)
{
    load_basic();
    crs_params_t par = c.par;
    par.start_m = 200;
    crs_set_params(&c, &par);
    crs_on_distance_reset(&c);   // nouvelle course : départ à 200 m
    crs_out_t o;
    crs_tick(&c, 0, 1000, true, true, 10000, &o);
    TEST_ASSERT_EQUAL_INT32(200, c.pos_m);
    TEST_ASSERT_EQUAL_INT16(40, o.incline_dp);
    crs_set_position(&c, 100, 700);   // recaler : 700 m maintenant
    crs_tick(&c, 150, 1000, true, true, 20000, &o);
    TEST_ASSERT_EQUAL_INT32(750, c.pos_m);
}

static void test_disable_flattens(void)
{
    load_basic();
    crs_out_t o;
    crs_tick(&c, 250, 1000, true, true, 10000, &o);
    crs_note_sent(&c, 40, 10000);
    crs_params_t par = c.par;
    par.enabled = false;
    crs_set_params(&c, &par);
    crs_tick(&c, 260, 1000, true, true, 16000, &o);
    TEST_ASSERT_TRUE(o.cmd);
    TEST_ASSERT_EQUAL_INT16(0, o.incline_dp);
    crs_note_sent(&c, 0, 16000);
    crs_tick(&c, 300, 1000, true, true, 30000, &o);
    TEST_ASSERT_FALSE(o.cmd);
    // retrait du parcours pendant une montée : retour à plat aussi
    load_basic();
    crs_note_sent(&c, 40, 40000);
    crs_unload(&c);
    crs_tick(&c, 300, 1000, true, true, 46000, &o);
    TEST_ASSERT_TRUE(o.cmd);
    TEST_ASSERT_EQUAL_INT16(0, o.incline_dp);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_parse_errors);
    RUN_TEST(test_follow_profile);
    RUN_TEST(test_limits_scale_and_gap);
    RUN_TEST(test_hysteresis);
    RUN_TEST(test_console_suspends);
    RUN_TEST(test_position_and_reset);
    RUN_TEST(test_disable_flattens);
    return UNITY_END();
}
