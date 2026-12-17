#include <string.h>
#include <unity.h>
#include "profiles.h"

void setUp(void) {}
void tearDown(void) {}

static const prof_defaults_t D = {400, 800, 1150};

static void test_create_then_find(void)
{
    profiles_t t;
    prof_init(&t);
    bool created;
    char ev[PROF_NAME_MAX + 1];
    int i = prof_use(&t, "m-0123456789abcdef", "Montre B4313", &D, &created, ev);
    TEST_ASSERT_EQUAL(0, i);
    TEST_ASSERT_TRUE(created);
    TEST_ASSERT_EQUAL_STRING("", ev);
    TEST_ASSERT_EQUAL_STRING("Montre B4313", t.p[0].name);
    TEST_ASSERT_EQUAL(400, t.p[0].open_cs);
    TEST_ASSERT_EQUAL(0, t.p[0].limit_cs);
    i = prof_use(&t, "m-0123456789abcdef", "autre", &D, &created, ev);
    TEST_ASSERT_EQUAL(0, i);
    TEST_ASSERT_FALSE(created);
    TEST_ASSERT_EQUAL_STRING("Montre B4313", t.p[0].name);
    TEST_ASSERT_TRUE(prof_valid(&t));
}

static void test_refuses_non_watch_ids(void)
{
    profiles_t t;
    prof_init(&t);
    bool created;
    TEST_ASSERT_EQUAL(-1, prof_use(&t, "t-0123456789abcdef", "x", &D, &created, NULL));
    TEST_ASSERT_EQUAL(-1, prof_use(&t, "", "x", &D, &created, NULL));
    TEST_ASSERT_EQUAL(-1, prof_use(&t, "m-01234567\"9abcdef", "x", &D, &created, NULL));
    TEST_ASSERT_EQUAL(0, t.n);
}

static void test_full_evicts_least_recent(void)
{
    profiles_t t;
    prof_init(&t);
    bool created;
    char ev[PROF_NAME_MAX + 1];
    const char *ids[] = {"m-01", "m-02", "m-03", "m-04", "m-05"};
    const char *names[] = {"A", "B", "C", "D", "E"};
    for (int k = 0; k < 4; k++) prof_use(&t, ids[k], names[k], &D, &created, ev);
    prof_use(&t, "m-01", "", &D, &created, ev);   // A redevient récent : B est le plus ancien
    int i = prof_use(&t, ids[4], names[4], &D, &created, ev);
    TEST_ASSERT_TRUE(created);
    TEST_ASSERT_EQUAL_STRING("B", ev);
    TEST_ASSERT_EQUAL(PROF_MAX, t.n);
    TEST_ASSERT_EQUAL(-1, prof_find(&t, "m-02"));
    TEST_ASSERT_EQUAL_STRING("E", t.p[i].name);
    TEST_ASSERT_TRUE(prof_valid(&t));
}

static void test_limit_never_above_box(void)
{
    profile_t p;
    memset(&p, 0, sizeof p);
    TEST_ASSERT_EQUAL(600, prof_limit(600, &p));
    TEST_ASSERT_TRUE(prof_set_values(&p, 450, 400, 400, 1000));
    TEST_ASSERT_EQUAL(450, prof_limit(600, &p));
    TEST_ASSERT_TRUE(prof_set_values(&p, 1200, 400, 400, 1000));
    TEST_ASSERT_EQUAL(600, prof_limit(600, &p));   // jamais au-dessus du boîtier
    TEST_ASSERT_EQUAL(600, prof_limit(600, NULL));
}

static void test_values_checked(void)
{
    profile_t p;
    memset(&p, 0, sizeof p);
    TEST_ASSERT_TRUE(prof_set_values(&p, 0, 400, 800, 1150));
    TEST_ASSERT_FALSE(prof_set_values(&p, 0, 400, 1200, 1150));   // min > max
    TEST_ASSERT_FALSE(prof_set_values(&p, 50, 400, 800, 1150));   // limite trop basse
    TEST_ASSERT_FALSE(prof_set_values(&p, 0, 2100, 800, 1150));   // étape ouverte trop rapide
    TEST_ASSERT_EQUAL(400, p.open_cs);                            // rien changé
}

static void test_name_sanitized(void)
{
    profile_t p;
    memset(&p, 0, sizeof p);
    TEST_ASSERT_TRUE(prof_set_name(&p, "  Sébastien <\"x\"> & co  "));
    TEST_ASSERT_EQUAL_STRING("Sébastien x  co", p.name);
    TEST_ASSERT_FALSE(prof_set_name(&p, " <> "));
    TEST_ASSERT_EQUAL_STRING("Sébastien x  co", p.name);   // gardé
    // coupé sans casser un caractère : 23 « a » puis « é » (2 octets) dépasse 24 octets
    TEST_ASSERT_TRUE(prof_set_name(&p, "aaaaaaaaaaaaaaaaaaaaaaaéb"));
    TEST_ASSERT_EQUAL(23, strlen(p.name));
    TEST_ASSERT_TRUE(prof_set_name(&p, "abc\xC3"));   // séquence UTF-8 tronquée ignorée
    TEST_ASSERT_EQUAL_STRING("abc", p.name);
}

static void test_valid_rejects_garbage(void)
{
    profiles_t t;
    prof_init(&t);
    bool created;
    prof_use(&t, "m-0a", "A", &D, &created, NULL);
    TEST_ASSERT_TRUE(prof_valid(&t));
    profiles_t b = t;
    b.version = 9;
    TEST_ASSERT_FALSE(prof_valid(&b));
    b = t;
    b.p[0].hr_min_cs = 2000;
    TEST_ASSERT_FALSE(prof_valid(&b));
    b = t;
    memset(b.p[0].name, 'x', sizeof b.p[0].name);
    TEST_ASSERT_FALSE(prof_valid(&b));
    b = t;
    b.p[0].learn.n = 9;
    TEST_ASSERT_FALSE(prof_valid(&b));
}

static void test_remove(void)
{
    profiles_t t;
    prof_init(&t);
    bool created;
    prof_use(&t, "m-01", "A", &D, &created, NULL);
    prof_use(&t, "m-02", "B", &D, &created, NULL);
    TEST_ASSERT_TRUE(prof_remove(&t, 0));
    TEST_ASSERT_EQUAL(1, t.n);
    TEST_ASSERT_EQUAL_STRING("B", t.p[0].name);
    TEST_ASSERT_FALSE(prof_remove(&t, 3));
}

// ---------- vitesse de départ apprise ----------

static void test_learn_lookup(void)
{
    hrlearn_t l;
    hrl_clear(&l);
    TEST_ASSERT_EQUAL(0, hrl_lookup(&l, 135));
    hrl_record(&l, 135, 984);    // arrondi à 0,1 km/h
    TEST_ASSERT_EQUAL(980, hrl_lookup(&l, 135));
    TEST_ASSERT_EQUAL(1010, hrl_lookup(&l, 144));   // +9 bpm : +0,3 km/h (pente de hrreg)
    TEST_ASSERT_EQUAL(0, hrl_lookup(&l, 146));      // trop loin : rien
    hrl_record(&l, 155, 1180);
    TEST_ASSERT_EQUAL(1080, hrl_lookup(&l, 145));   // interpolée entre 135 et 155
    TEST_ASSERT_TRUE(hrl_valid(&l));
}

static void test_learn_average_and_full(void)
{
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 135, 1000);
    hrl_record(&l, 136, 1040);   // même FC : 3/4 ancienne + 1/4 nouvelle
    TEST_ASSERT_EQUAL(1, l.n);
    TEST_ASSERT_EQUAL(1010, l.cs[0]);
    for (int b = 100; b <= 170; b += 14) hrl_record(&l, (uint8_t)b, (uint16_t)(b * 7));
    TEST_ASSERT_EQUAL(HRL_N, l.n);
    TEST_ASSERT_TRUE(hrl_valid(&l));
    hrl_record(&l, 20, 900);     // FC invalide : ignorée
    hrl_record(&l, 120, 50);     // vitesse invalide : ignorée
    TEST_ASSERT_TRUE(hrl_valid(&l));
}

static void test_learnable_only_when_stable(void)
{
    hrreg_t r;
    hrreg_params_t p = {135, 900, 700, 1200};
    uint32_t t = 1000;
    hrreg_start(&r, &p, t);
    uint8_t bpm;
    uint16_t cs;
    // FC dans la zone morte pendant 6 min
    while (t < 1000 + 360000) {
        t += 1000;
        hrreg_on_hr(&r, 136, t);
        hrreg_tick(&r, t);
    }
    TEST_ASSERT_TRUE(hrreg_learnable(&r, t, &bpm, &cs));
    TEST_ASSERT_EQUAL(135, bpm);
    TEST_ASSERT_EQUAL(900, cs);
    // trop court
    hrreg_start(&r, &p, t);
    for (uint32_t e = t + 120000; t < e;) {
        t += 1000;
        hrreg_on_hr(&r, 136, t);
        hrreg_tick(&r, t);
    }
    TEST_ASSERT_FALSE(hrreg_learnable(&r, t, &bpm, &cs));
    // FC hors zone : la dernière période corrige, pas d'apprentissage
    hrreg_start(&r, &p, t);
    for (uint32_t e = t + 360000; t < e;) {
        t += 1000;
        hrreg_on_hr(&r, 150, t);
        hrreg_tick(&r, t);
    }
    TEST_ASSERT_FALSE(hrreg_learnable(&r, t, &bpm, &cs));
}

// ---------- montre suivie « Automatique » ----------

static bool auto_run(prof_auto_t *a, int8_t rssi, bool stale, uint8_t seq, uint32_t *t, uint32_t until, int *avg)
{
    bool r = false;
    for (; *t < until; *t += 1000) {
        prof_auto_in_t in = {true, true, seq, rssi, stale, *t};
        if (prof_auto_tick(a, &in, avg)) r = true;
    }
    return r;
}

static void test_auto_far_watch_released_once(void)
{
    prof_auto_t a = {0};
    uint32_t t = 0;
    int avg = 0;
    TEST_ASSERT_FALSE(auto_run(&a, -82, false, 1, &t, 9000, &avg));   // pas encore 10 s
    TEST_ASSERT_TRUE(auto_run(&a, -82, false, 1, &t, 12000, &avg));
    TEST_ASSERT_EQUAL(-82, avg);
    TEST_ASSERT_FALSE(auto_run(&a, -82, false, 1, &t, 40000, &avg));  // une fois par connexion
    TEST_ASSERT_TRUE(auto_run(&a, -82, false, 2, &t, 52000, &avg));   // nouvelle connexion
}

static void test_auto_near_watch_kept(void)
{
    prof_auto_t a = {0};
    uint32_t t = 0;
    int avg = 0;
    TEST_ASSERT_FALSE(auto_run(&a, -58, true, 1, &t, 60000, &avg));   // au poignet, même chrono déjà lancé
    prof_auto_t b = {0};
    t = 0;
    TEST_ASSERT_FALSE(auto_run(&b, -70, false, 1, &t, 60000, &avg));  // à mi-distance, chrono arrêté : gardée
    prof_auto_t c = {0};
    t = 0;
    TEST_ASSERT_TRUE(auto_run(&c, -70, true, 1, &t, 60000, &avg));    // mi-distance et chrono d'avant : libérée
}

static void test_auto_only_when_armed(void)
{
    prof_auto_t a = {0};
    int avg = 0;
    for (uint32_t t = 0; t < 60000; t += 1000) {
        prof_auto_in_t in = {false, true, 1, -90, true, t};   // bande en marche (suivi pas « armé ») : jamais
        TEST_ASSERT_FALSE(prof_auto_tick(&a, &in, &avg));
    }
    prof_auto_t b = {0};
    for (uint32_t t = 0; t < 60000; t += 1000) {
        prof_auto_in_t in = {true, true, 1, 0, false, t};      // signal inconnu (ancien relais) : rien
        TEST_ASSERT_FALSE(prof_auto_tick(&b, &in, &avg));
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_create_then_find);
    RUN_TEST(test_refuses_non_watch_ids);
    RUN_TEST(test_full_evicts_least_recent);
    RUN_TEST(test_limit_never_above_box);
    RUN_TEST(test_values_checked);
    RUN_TEST(test_name_sanitized);
    RUN_TEST(test_valid_rejects_garbage);
    RUN_TEST(test_remove);
    RUN_TEST(test_learn_lookup);
    RUN_TEST(test_learn_average_and_full);
    RUN_TEST(test_learnable_only_when_stable);
    RUN_TEST(test_auto_far_watch_released_once);
    RUN_TEST(test_auto_near_watch_kept);
    RUN_TEST(test_auto_only_when_armed);
    return UNITY_END();
}
