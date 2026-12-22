#include <unity.h>
#include "safety.h"

void setUp(void) {}
void tearDown(void) {}

static void test_clamp(void)
{
    safety_t s;
    safety_init(&s, 600);
    TEST_ASSERT_EQUAL_UINT16(600, safety_clamp_speed(&s, 800));   // limite utilisateur
    TEST_ASSERT_EQUAL_UINT16(0, safety_clamp_speed(&s, 0));
    safety_set_range(&s, 100, 1800, 10);
    safety_set_user_limit(&s, 2500);
    TEST_ASSERT_EQUAL_UINT16(1800, safety_clamp_speed(&s, 2000));  // max du tapis
    TEST_ASSERT_EQUAL_UINT16(100, safety_clamp_speed(&s, 50));
    TEST_ASSERT_EQUAL_UINT16(1030, safety_clamp_speed(&s, 1029));  // arrondi au pas
    safety_set_user_limit(&s, 1155);
    TEST_ASSERT_EQUAL_UINT16(1150, safety_clamp_speed(&s, 1200));  // jamais au-dessus
}

static void test_boot_suspended(void)
{
    safety_t s;
    safety_init(&s, 0);
    TEST_ASSERT_TRUE(s.suspended);
    TEST_ASSERT_EQUAL(SUSP_BOOT, s.reason);
    TEST_ASSERT_EQUAL_UINT16(SAFETY_DEFAULT_LIMIT_CS, s.user_limit_cs);
}

static void test_echo_and_console(void)
{
    safety_t s;
    safety_init(&s, 600);
    safety_resume(&s);
    safety_note_sent_speed(&s, 300, 1000);
    TEST_ASSERT_EQUAL(SEV_ECHO, safety_on_status(&s, 0x05, true, 300, 1200));
    TEST_ASSERT_FALSE(s.suspended);
    // même valeur une 2e fois : plus d'écho attendu -> console
    TEST_ASSERT_EQUAL(SEV_CONSOLE_SPEED, safety_on_status(&s, 0x05, true, 300, 1300));
    TEST_ASSERT_TRUE(s.suspended);
    TEST_ASSERT_EQUAL(SUSP_CONSOLE_SPEED, s.reason);
}

static void test_echo_expires(void)
{
    safety_t s;
    safety_init(&s, 600);
    safety_resume(&s);
    safety_note_sent_speed(&s, 450, 0);
    TEST_ASSERT_EQUAL(SEV_CONSOLE_SPEED, safety_on_status(&s, 0x05, true, 450, 3500));
}

static void test_stop_start_echo(void)
{
    safety_t s;
    safety_init(&s, 600);
    safety_resume(&s);
    safety_note_sent_stop(&s, 0);
    TEST_ASSERT_EQUAL(SEV_ECHO, safety_on_status(&s, 0x02, true, 2, 500));
    TEST_ASSERT_FALSE(s.suspended);
    TEST_ASSERT_EQUAL(SEV_CONSOLE_PAUSE, safety_on_status(&s, 0x02, true, 2, 600));
    TEST_ASSERT_TRUE(s.suspended);
    // T900D : écho de notre Stop 4,9 s après l'envoi (relevé du 2026-12-16) ; au-delà de 8 s, geste.
    safety_resume(&s);
    safety_note_sent_stop(&s, 10000);
    TEST_ASSERT_EQUAL(SEV_ECHO, safety_on_status(&s, 0x02, true, 1, 14900));
    TEST_ASSERT_FALSE(s.suspended);
    safety_note_sent_stop(&s, 20000);
    TEST_ASSERT_EQUAL(SEV_CONSOLE_STOP, safety_on_status(&s, 0x02, true, 1, 28500));
    TEST_ASSERT_TRUE(s.suspended);
    safety_resume(&s);
    safety_note_sent_start(&s, 1000);
    TEST_ASSERT_EQUAL(SEV_ECHO, safety_on_status(&s, 0x04, false, 0, 1100));
    TEST_ASSERT_EQUAL(SEV_CONSOLE_START, safety_on_status(&s, 0x04, false, 0, 1200));
    TEST_ASSERT_FALSE(s.suspended);   // un démarrage ne suspend pas
}

static void test_key_and_control_lost(void)
{
    safety_t s;
    safety_init(&s, 600);
    safety_resume(&s);
    TEST_ASSERT_EQUAL(SEV_SAFETY_KEY, safety_on_status(&s, 0x03, false, 0, 0));
    TEST_ASSERT_EQUAL(SUSP_SAFETY_KEY, s.reason);
    safety_resume(&s);
    TEST_ASSERT_EQUAL(SEV_CONTROL_LOST, safety_on_status(&s, 0xFF, false, 0, 0));
    TEST_ASSERT_TRUE(s.suspended);
    TEST_ASSERT_EQUAL(SEV_IGNORED, safety_on_status(&s, 0x06, true, 10, 0));
}

// Clé retirée, remise, Start : le T900D annonce sa vitesse d'avant l'arrêt en 0x05 ; ce n'est pas « + ».
static void test_restart_speed(void)
{
    safety_t s;
    safety_init(&s, 1600);
    safety_resume(&s);
    beltstop_t b = {0};
    TEST_ASSERT_FALSE(bs_on_speed(&b, 1010));
    TEST_ASSERT_EQUAL(SEV_SAFETY_KEY, safety_on_status(&s, 0x03, false, 0, 0));
    bs_on_stop(&b, 1010);
    TEST_ASSERT_FALSE(bs_on_speed(&b, 1010));     // dernière donnée d'avant l'arrêt : pas une relance
    TEST_ASSERT_FALSE(bs_on_speed(&b, 0));
    TEST_ASSERT_EQUAL(SEV_CONSOLE_STOP, safety_on_status(&s, 0x02, true, 1, 5000));   // clé remise
    bs_on_stop(&b, 0);
    TEST_ASSERT_EQUAL_UINT16(1010, b.stop_cs);
    TEST_ASSERT_EQUAL(SEV_CONSOLE_START, safety_on_status(&s, 0x04, false, 0, 10000));
    safety_resume(&s);
    safety_note_restart(&s, b.stop_cs, 10000);
    TEST_ASSERT_EQUAL(SEV_ECHO, safety_on_status(&s, 0x05, true, 1010, 14000));
    TEST_ASSERT_FALSE(s.suspended);
    TEST_ASSERT_EQUAL(SEV_CONSOLE_SPEED, safety_on_status(&s, 0x05, true, 1010, 14500));   // une fois
    // autre valeur : geste à la console
    safety_resume(&s);
    safety_note_restart(&s, 1010, 20000);
    TEST_ASSERT_EQUAL(SEV_CONSOLE_SPEED, safety_on_status(&s, 0x05, true, 1050, 21000));
    TEST_ASSERT_TRUE(s.suspended);
}

static void test_restart_seen_by_speed(void)
{
    beltstop_t b = {0};
    TEST_ASSERT_FALSE(bs_on_speed(&b, 0));
    TEST_ASSERT_FALSE(bs_on_speed(&b, 800));      // départ sans arrêt console
    bs_on_stop(&b, 800);
    TEST_ASSERT_FALSE(bs_on_speed(&b, 0));
    TEST_ASSERT_TRUE(bs_on_speed(&b, 100));
    TEST_ASSERT_FALSE(bs_on_speed(&b, 800));      // une seule fois
    bs_on_stop(&b, 800);
    TEST_ASSERT_FALSE(bs_on_speed(&b, 0));
    bs_clear(&b);                                 // STOP de la page ou notre départ
    TEST_ASSERT_FALSE(bs_on_speed(&b, 100));
}

// Deux Status pendant le même arrêt (Stop puis clé) : la vitesse d'avant l'arrêt reste celle du premier.
static void test_stop_speed_kept(void)
{
    beltstop_t b = {0};
    TEST_ASSERT_FALSE(bs_on_speed(&b, 800));
    bs_on_stop(&b, 800);
    TEST_ASSERT_FALSE(bs_on_speed(&b, 400));      // décélération
    TEST_ASSERT_FALSE(bs_on_speed(&b, 0));
    bs_on_stop(&b, 0);                            // clé retirée bande arrêtée
    TEST_ASSERT_EQUAL_UINT16(800, b.stop_cs);
    TEST_ASSERT_TRUE(bs_on_speed(&b, 100));       // relance : arrêt terminé
    TEST_ASSERT_FALSE(bs_on_speed(&b, 600));
    bs_on_stop(&b, 600);                          // arrêt suivant : nouvelle vitesse
    TEST_ASSERT_EQUAL_UINT16(600, b.stop_cs);
}

static void test_warning_rule(void)
{
    TEST_ASSERT_FALSE(safety_requires_warning(400, 440));
    TEST_ASSERT_TRUE(safety_requires_warning(400, 450));
    TEST_ASSERT_FALSE(safety_requires_warning(700, 400));
}

static void test_cmdcheck_applied(void)
{
    cmdcheck_t c = {0};
    TEST_ASSERT_EQUAL(CC_NONE, cc_check(&c, 450, true, 0));
    cc_on_sent_speed(&c, 300, 1000);
    TEST_ASSERT_EQUAL(CC_NONE, cc_check(&c, 450, true, 2000));      // le tapis n'a pas encore suivi
    TEST_ASSERT_EQUAL(CC_APPLIED, cc_check(&c, 300, true, 2500));
    TEST_ASSERT_EQUAL(CC_NONE, cc_check(&c, 450, true, 9000));      // vérification terminée
}

static void test_cmdcheck_resend_then_fail(void)
{
    cmdcheck_t c = {0};
    cc_on_sent_speed(&c, 300, 0);
    TEST_ASSERT_EQUAL(CC_NONE, cc_check(&c, 450, true, 2999));
    TEST_ASSERT_EQUAL(CC_RESEND, cc_check(&c, 450, true, 3000));
    TEST_ASSERT_EQUAL(CC_NONE, cc_check(&c, 450, true, 3100));      // pas de renvoi en rafale
    cc_on_sent_speed(&c, 300, 3200);                                 // le renvoi part : compteur gardé
    TEST_ASSERT_EQUAL(CC_RESEND, cc_check(&c, 450, true, 6200));
    cc_on_sent_speed(&c, 300, 6300);
    TEST_ASSERT_EQUAL(CC_NONE, cc_check(&c, 450, true, 9000));
    TEST_ASSERT_EQUAL(CC_FAIL, cc_check(&c, 450, true, 9300));
    TEST_ASSERT_FALSE(c.on);
}

static void test_cmdcheck_new_value_resets_and_stale_waits(void)
{
    cmdcheck_t c = {0};
    cc_on_sent_speed(&c, 300, 0);
    TEST_ASSERT_EQUAL(CC_RESEND, cc_check(&c, 450, true, 3000));
    cc_on_sent_speed(&c, 350, 3500);                                 // nouvelle consigne : compteur à 0
    TEST_ASSERT_EQUAL(0, c.retries);
    TEST_ASSERT_EQUAL(CC_NONE, cc_check(&c, 450, false, 9000));     // données du tapis trop vieilles
    TEST_ASSERT_EQUAL(CC_APPLIED, cc_check(&c, 354, true, 9100));   // tolérance 0,05 km/h
    cc_on_sent_speed(&c, 300, 0);
    cc_cancel(&c);
    TEST_ASSERT_EQUAL(CC_NONE, cc_check(&c, 450, true, 10000));
}

// Arrêt sans réponse : renvoyé 3 fois, puis signalé ; confirmé : plus rien.
static void test_stopcheck(void)
{
    stopcheck_t c = {0};
    TEST_ASSERT_EQUAL(SC_NONE, sc_check(&c, false, 100000));
    sc_ask(&c, 1, 1000);
    TEST_ASSERT_EQUAL(SC_NONE, sc_check(&c, false, 999));     // heure lue juste avant la demande
    sc_on_sent(&c, 1100);
    TEST_ASSERT_EQUAL(SC_NONE, sc_check(&c, false, 4500));
    TEST_ASSERT_EQUAL(SC_NONE, sc_check(&c, true, 4700));     // encore dans la file
    int n = 0;
    uint32_t t = 4600;
    sc_action_t a = SC_NONE;
    for (; t < 60000 && a != SC_FAIL; t += 100) {
        a = sc_check(&c, false, t);
        if (a == SC_RESEND) n++;
    }
    TEST_ASSERT_EQUAL(SC_RETRIES, n);
    TEST_ASSERT_TRUE(t < 22000);
    TEST_ASSERT_EQUAL(SC_NONE, sc_check(&c, false, t + 5000));
    sc_ask(&c, 2, 70000);
    sc_done(&c);
    TEST_ASSERT_EQUAL(SC_NONE, sc_check(&c, false, 80000));
    // demandé juste avant que le tapis soit prêt : part tout de suite, pas 3,5 s plus tard
    sc_ask(&c, 1, 90000);
    TEST_ASSERT_EQUAL(SC_NONE, sc_check(&c, false, 90200));
    sc_hurry(&c, 90200);
    TEST_ASSERT_EQUAL(SC_RESEND, sc_check(&c, false, 90200));
    sc_done(&c);
    sc_hurry(&c, 91000);   // rien en attente : rien ne part
    TEST_ASSERT_EQUAL(SC_NONE, sc_check(&c, false, 91000));
    // demandé pendant une longue coupure : périmé, jamais renvoyé
    sc_ask(&c, 1, 100000);
    TEST_ASSERT_EQUAL(SC_FAIL, sc_check(&c, false, 121000));
    // geste à la console, arrêt encore dans la file : un renvoi ancien est abandonné, un STOP récent reste
    sc_ask(&c, 1, 200000);
    TEST_ASSERT_FALSE(sc_console(&c, 201000));
    TEST_ASSERT_TRUE(c.on);
    TEST_ASSERT_EQUAL(SC_RESEND, sc_check(&c, false, 203600));
    TEST_ASSERT_TRUE(sc_console(&c, 204000));
    TEST_ASSERT_EQUAL(SC_NONE, sc_check(&c, false, 209000));
    TEST_ASSERT_TRUE(sc_console(&c, 210000));   // déjà abandonné : retiré aussi
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_cmdcheck_applied);
    RUN_TEST(test_cmdcheck_resend_then_fail);
    RUN_TEST(test_cmdcheck_new_value_resets_and_stale_waits);
    RUN_TEST(test_clamp);
    RUN_TEST(test_boot_suspended);
    RUN_TEST(test_echo_and_console);
    RUN_TEST(test_echo_expires);
    RUN_TEST(test_stop_start_echo);
    RUN_TEST(test_key_and_control_lost);
    RUN_TEST(test_restart_speed);
    RUN_TEST(test_restart_seen_by_speed);
    RUN_TEST(test_stop_speed_kept);
    RUN_TEST(test_warning_rule);
    RUN_TEST(test_stopcheck);
    return UNITY_END();
}
