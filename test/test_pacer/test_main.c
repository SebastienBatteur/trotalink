#include <string.h>
#include <unity.h>
#include "pacer.h"

void setUp(void) {}
void tearDown(void) {}

static pacer_in_t in_step(uint32_t id, uint16_t cs)
{
    pacer_in_t in;
    memset(&in, 0, sizeof in);
    in.step_id = id;
    in.desired_cs = cs;
    return in;
}

static void test_decrease_and_small_increase_immediate(void)
{
    pacer_t p;
    pacer_out_t o;
    pacer_reset(&p, 700);
    pacer_in_t in = in_step(1, 400);
    pacer_tick(&p, &in, 0, &o);
    TEST_ASSERT_TRUE(o.send);
    TEST_ASSERT_EQUAL_UINT16(400, o.send_cs);
    in.desired_cs = 440;
    pacer_tick(&p, &in, 100, &o);
    TEST_ASSERT_TRUE(o.send);
    TEST_ASSERT_FALSE(o.warning);
}

static void test_big_increase_warns_5s(void)
{
    pacer_t p;
    pacer_out_t o;
    pacer_reset(&p, 400);
    pacer_in_t in = in_step(1, 700);
    pacer_tick(&p, &in, 0, &o);
    TEST_ASSERT_FALSE(o.send);
    TEST_ASSERT_TRUE(o.warning);
    pacer_tick(&p, &in, 4900, &o);
    TEST_ASSERT_TRUE(o.warning);
    TEST_ASSERT_FALSE(o.send);
    pacer_tick(&p, &in, 5000, &o);
    TEST_ASSERT_TRUE(o.send);
    TEST_ASSERT_EQUAL_UINT16(700, o.send_cs);
}

// Limite abaissée pendant une hausse anticipée : baisse tout de suite, sans attendre l'étape suivante.
static void test_presend_follows_lower_limit(void)
{
    pacer_t p;
    pacer_out_t o;
    pacer_reset(&p, 600);
    pacer_in_t in = in_step(1, 600);
    in.next_valid = in.remaining_known = true;
    in.next_cs = 1020;
    in.max_cs = 1200;
    in.step_total_ms = 120000;
    in.remaining_ms = 10000;
    pacer_tick(&p, &in, 0, &o);
    pacer_tick(&p, &in, 5000, &o);
    TEST_ASSERT_EQUAL_UINT16(1020, o.send_cs);
    in.max_cs = 1100;                        // toujours au-dessus : rien
    pacer_tick(&p, &in, 5100, &o);
    TEST_ASSERT_FALSE(o.send);
    in.max_cs = in.next_cs = 800;
    pacer_tick(&p, &in, 5200, &o);
    TEST_ASSERT_TRUE(o.send);
    TEST_ASSERT_EQUAL_UINT16(800, o.send_cs);
    pacer_tick(&p, &in, 5300, &o);
    TEST_ASSERT_FALSE(o.send);               // tenue jusqu'au changement d'étape
}

// Répétitions 4 -> 7 km/h : envoi ~8,7 s avant le palier, alerte 5 s avant l'envoi.
static void test_anticipation(void)
{
    pacer_t p;
    pacer_out_t o;
    pacer_reset(&p, 400);
    pacer_in_t in = in_step(1, 400);
    in.next_valid = true;
    in.next_cs = 700;
    in.remaining_known = true;
    in.step_total_ms = 60000;
    uint32_t lead = pacer_lead_ms(400, 700, 60000);
    TEST_ASSERT_UINT32_WITHIN(1, 8666, lead);

    uint32_t sent_at = 0, warn_at = 0;
    for (uint32_t t = 0; t <= 60000; t += 100) {
        in.remaining_ms = 60000 - t;
        pacer_tick(&p, &in, t, &o);
        if (o.warning && !warn_at) warn_at = t;
        if (o.send) { sent_at = t; TEST_ASSERT_TRUE(o.anticipated); break; }
    }
    TEST_ASSERT_UINT32_WITHIN(100, 60000 - lead - 5000, warn_at);
    TEST_ASSERT_EQUAL_UINT32(warn_at + 5000, sent_at);
    // la consigne anticipée est tenue jusqu'au changement d'étape
    in.remaining_ms = 1000;
    pacer_tick(&p, &in, sent_at + 100, &o);
    TEST_ASSERT_FALSE(o.send);
    // nouvelle étape à 7 km/h : rien à renvoyer
    pacer_in_t in2 = in_step(2, 700);
    pacer_tick(&p, &in2, 60000, &o);
    TEST_ASSERT_FALSE(o.send);
    TEST_ASSERT_FALSE(o.warning);
    // étape suivante plus lente : baisse au changement d'étape seulement
    pacer_in_t in3 = in_step(3, 400);
    pacer_tick(&p, &in3, 105000, &o);
    TEST_ASSERT_TRUE(o.send);
    TEST_ASSERT_EQUAL_UINT16(400, o.send_cs);
}

static void test_lead_capped_half_step(void)
{
    TEST_ASSERT_EQUAL_UINT32(22500, pacer_lead_ms(400, 1700, 45000));
    TEST_ASSERT_UINT32_WITHIN(1, 19333, pacer_lead_ms(920, 1700, 45000));
    TEST_ASSERT_EQUAL_UINT32(0, pacer_lead_ms(700, 400, 45000));
}

static void test_small_anticipation_no_warning(void)
{
    pacer_t p;
    pacer_out_t o;
    pacer_reset(&p, 1000);
    pacer_in_t in = in_step(1, 1000);
    in.next_valid = true;
    in.next_cs = 1030;
    in.remaining_known = true;
    in.step_total_ms = 60000;
    in.remaining_ms = 2600;
    pacer_tick(&p, &in, 0, &o);
    TEST_ASSERT_TRUE(o.send);
    TEST_ASSERT_FALSE(o.warning);
}

// Cible relevée pendant l'alerte : 5 s complètes si elle monte d'au moins 0,5 km/h, en une ou plusieurs fois.
static void test_warning_restarts_when_target_rises(void)
{
    pacer_t q;
    pacer_in_t i;
    pacer_out_t u;
    memset(&i, 0, sizeof i);
    i.step_id = 1;
    for (int k = 0; k < 2; k++) {
        pacer_reset(&q, 600);
        uint32_t sent = 0;
        for (uint32_t n = 0; n < 15000 && !sent; n += 100) {
            i.desired_cs = n < 4000 ? 800 : k == 0 ? 1020 : n < 4500 ? 840 : 880;
            pacer_tick(&q, &i, n, &u);
            if (u.send) sent = n;
        }
        TEST_ASSERT_EQUAL_UINT32(k == 0 ? 9000 : 9500, sent);
        TEST_ASSERT_EQUAL_UINT16(k == 0 ? 1020 : 880, u.send_cs);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_decrease_and_small_increase_immediate);
    RUN_TEST(test_big_increase_warns_5s);
    RUN_TEST(test_anticipation);
    RUN_TEST(test_presend_follows_lower_limit);
    RUN_TEST(test_lead_capped_half_step);
    RUN_TEST(test_small_anticipation_no_warning);
    RUN_TEST(test_warning_restarts_when_target_rises);
    return UNITY_END();
}
