#include <string.h>
#include <unity.h>
#include "workout.h"

void setUp(void) {}
void tearDown(void) {}

static void test_parse_seuil(void)
{
    workout_t w;
    char err[64];
    TEST_ASSERT_TRUE(workout_parse("10:00 5:50\n15:00 4:45\n10:00 10.3", &w, err, sizeof err));
    TEST_ASSERT_EQUAL(3, w.n);
    TEST_ASSERT_EQUAL_UINT32(600, w.steps[0].dur_s);
    TEST_ASSERT_EQUAL_UINT16(1029, w.steps[0].speed_cs);    // 5:50 /km
    TEST_ASSERT_EQUAL_UINT16(1263, w.steps[1].speed_cs);    // 4:45 /km
    TEST_ASSERT_EQUAL_UINT16(1030, w.steps[2].speed_cs);
    TEST_ASSERT_EQUAL_UINT32(2100, workout_total_s(&w));
}

static void test_parse_hr_and_misc(void)
{
    workout_t w;
    char err[64];
    TEST_ASSERT_TRUE(workout_parse("# base\n38:00 fc 135 9,5 8 11.5;45 4", &w, err, sizeof err));
    TEST_ASSERT_EQUAL(2, w.n);
    TEST_ASSERT_EQUAL(WK_HR, w.steps[0].kind);
    TEST_ASSERT_EQUAL_UINT8(135, w.steps[0].hr_bpm);
    TEST_ASSERT_EQUAL_UINT16(950, w.steps[0].hr_start_cs);
    TEST_ASSERT_EQUAL_UINT16(800, w.steps[0].hr_min_cs);
    TEST_ASSERT_EQUAL_UINT16(1150, w.steps[0].hr_max_cs);
    TEST_ASSERT_EQUAL_UINT32(45, w.steps[1].dur_s);
    TEST_ASSERT_EQUAL_UINT16(400, w.steps[1].speed_cs);
}

static void test_parse_errors(void)
{
    workout_t w;
    char err[64];
    TEST_ASSERT_FALSE(workout_parse("", &w, err, sizeof err));
    TEST_ASSERT_FALSE(workout_parse("10:00 abc", &w, err, sizeof err));
    TEST_ASSERT_FALSE(workout_parse("1:00 5\nxx 5", &w, err, sizeof err));
    TEST_ASSERT_EQUAL_STRING("ligne 2 : duree invalide", err);
    TEST_ASSERT_FALSE(workout_parse("1:00 fc 135 9", &w, err, sizeof err));
    TEST_ASSERT_FALSE(workout_parse("1:00 5 6", &w, err, sizeof err));
}

static safety_t sfty(void)
{
    safety_t s;
    safety_init(&s, 600);
    safety_set_range(&s, 100, 1800, 10);
    safety_resume(&s);
    return s;
}

// Test court : 30 s à 3, 30 s à 4,5, 30 s à 3.
static void test_runner_short(void)
{
    workout_t w;
    TEST_ASSERT_TRUE(workout_parse("30 3\n30 4.5\n30 3", &w, NULL, 0));
    safety_t s = sfty();
    runner_t r;
    runner_out_t o;
    runner_begin(&r, &w, 0);
    runner_tick(&r, &s, 100, &o);
    TEST_ASSERT_TRUE(o.warning);
    TEST_ASSERT_FALSE(o.cmd_start);
    uint32_t t = 100, start_at = 0, up_at = 0, down_at = 0, stop_at = 0, warn_up = 0;
    for (; t < 120000; t += 100) {
        runner_tick(&r, &s, t, &o);
        if (o.cmd_start) { start_at = t; TEST_ASSERT_EQUAL_UINT16(300, o.speed_cs); continue; }
        if (start_at && o.warning && !warn_up) warn_up = t;
        if (o.cmd_speed && o.speed_cs == 450) up_at = t;
        if (o.cmd_speed && o.speed_cs == 300 && up_at) down_at = t;
        if (o.cmd_stop) { stop_at = t; break; }
    }
    TEST_ASSERT_EQUAL_UINT32(5000, start_at);
    TEST_ASSERT_TRUE(warn_up > 0 && up_at - warn_up == 5000);
    TEST_ASSERT_TRUE(up_at < 35000);                         // anticipée
    TEST_ASSERT_UINT32_WITHIN(100, 65000, down_at);          // baisse au changement
    TEST_ASSERT_UINT32_WITHIN(100, 95000, stop_at);
    TEST_ASSERT_EQUAL(RS_DONE, r.state);
}

static void test_runner_suspend_freezes_time(void)
{
    workout_t w;
    TEST_ASSERT_TRUE(workout_parse("30 3\n30 3.2", &w, NULL, 0));
    safety_t s = sfty();
    runner_t r;
    runner_out_t o;
    runner_begin(&r, &w, 0);
    uint32_t t;
    for (t = 0; t <= 15000; t += 100) runner_tick(&r, &s, t, &o);   // 10 s de palier
    runner_suspend(&r, t);
    for (; t <= 45000; t += 100) {
        runner_tick(&r, &s, t, &o);
        TEST_ASSERT_FALSE(o.cmd_speed);
    }
    TEST_ASSERT_EQUAL(0, r.idx);
    runner_resume(&r, t);
    bool restarted = false;
    for (; t <= 51000; t += 100) {
        runner_tick(&r, &s, t, &o);
        if (o.cmd_start) restarted = true;
    }
    TEST_ASSERT_TRUE(restarted);
    TEST_ASSERT_EQUAL(0, r.idx);
    TEST_ASSERT_UINT32_WITHIN(300, 11000, r.step_elapsed_ms);
}

static void test_runner_clamps_to_limit(void)
{
    workout_t w;
    TEST_ASSERT_TRUE(workout_parse("60 8", &w, NULL, 0));
    safety_t s = sfty();
    runner_t r;
    runner_out_t o;
    runner_begin(&r, &w, 0);
    for (uint32_t t = 0; t <= 5000; t += 100) runner_tick(&r, &s, t, &o);
    TEST_ASSERT_TRUE(o.cmd_start);
    TEST_ASSERT_EQUAL_UINT16(600, o.speed_cs);
}

static void hr_run(runner_t *r, const safety_t *s, uint32_t *x, uint32_t ms, uint8_t bpm, runner_out_t *o)
{
    for (uint32_t end = *x + ms; *x < end; *x += 100) {
        if (bpm && *x % 1000 == 0) runner_on_hr(r, bpm, *x);
        runner_tick(r, s, *x, o);
    }
}

static void test_hr_limit_no_windup(void)
{
    safety_t s = sfty();
    workout_t w;
    runner_t r;
    runner_out_t o;
    uint32_t x = 0;
    TEST_ASSERT_TRUE(workout_parse("120:00 fc 135 6 4 12", &w, NULL, 0));
    runner_begin(&r, &w, 0);
    hr_run(&r, &s, &x, 1500000, 115, &o);
    TEST_ASSERT_EQUAL_UINT16(600, r.current_cs);
    hr_run(&r, &s, &x, 61000, 150, &o);
    TEST_ASSERT_TRUE(r.current_cs < 600);
}

// Limite relevée sans FC : la vitesse ne bouge pas ; la FC revenue, la hausse est annoncée.
static void test_hr_no_rise_without_hr(void)
{
    safety_t s = sfty();
    workout_t w;
    runner_t r;
    runner_out_t o;
    uint32_t x = 0;
    TEST_ASSERT_TRUE(workout_parse("120:00 fc 135 9 4 12", &w, NULL, 0));
    runner_begin(&r, &w, 0);
    hr_run(&r, &s, &x, 30000, 0, &o);
    TEST_ASSERT_EQUAL_UINT16(600, r.current_cs);
    safety_set_user_limit(&s, 1000);
    hr_run(&r, &s, &x, 30000, 0, &o);
    TEST_ASSERT_EQUAL_UINT16(600, r.current_cs);
    TEST_ASSERT_FALSE(o.warning);
    hr_run(&r, &s, &x, 3000, 130, &o);
    TEST_ASSERT_TRUE(o.warning);
    TEST_ASSERT_EQUAL_UINT16(600, r.current_cs);
    hr_run(&r, &s, &x, 5000, 130, &o);
    TEST_ASSERT_EQUAL_UINT16(900, r.current_cs);
}

// Limite relevée à la fin de l'alerte de départ : 5 s complètes pour la nouvelle vitesse.
static void test_start_warning_restarts(void)
{
    safety_t s = sfty();
    workout_t w;
    runner_t r;
    runner_out_t o;
    TEST_ASSERT_TRUE(workout_parse("600 10", &w, NULL, 0));
    runner_begin(&r, &w, 0);
    uint32_t started = 0;
    for (uint32_t x = 0; x < 15000 && !started; x += 100) {
        if (x == 4900) safety_set_user_limit(&s, 1000);
        runner_tick(&r, &s, x, &o);
        if (o.cmd_start) started = x;
    }
    TEST_ASSERT_EQUAL_UINT16(1000, o.speed_cs);
    TEST_ASSERT_EQUAL_UINT32(9900, started);
}

static void test_parse_hr_zero(void)
{
    workout_t w;
    char err[64];
    TEST_ASSERT_FALSE(workout_parse("10:00 fc 135 0 0 5", &w, err, sizeof err));
    TEST_ASSERT_FALSE(workout_parse("10:00 fc 135 4 0 5", &w, err, sizeof err));
    TEST_ASSERT_TRUE(workout_parse("10:00 fc 135 4 4 5", &w, err, sizeof err));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_parse_seuil);
    RUN_TEST(test_parse_hr_and_misc);
    RUN_TEST(test_parse_errors);
    RUN_TEST(test_runner_short);
    RUN_TEST(test_runner_suspend_freezes_time);
    RUN_TEST(test_runner_clamps_to_limit);
    RUN_TEST(test_hr_limit_no_windup);
    RUN_TEST(test_hr_no_rise_without_hr);
    RUN_TEST(test_start_warning_restarts);
    RUN_TEST(test_parse_hr_zero);
    return UNITY_END();
}
