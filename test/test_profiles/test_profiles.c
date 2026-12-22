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
    TEST_ASSERT_EQUAL(1070, hrl_lookup(&l, 144));   // une seule mesure : pente courante, 0,1 km/h par bpm
    TEST_ASSERT_EQUAL(830, hrl_lookup(&l, 120));
    TEST_ASSERT_EQUAL(1140, hrl_lookup(&l, 151));   // loin des mesures : droite prolongée
    TEST_ASSERT_EQUAL(0, hrl_lookup(&l, 100));      // la course prolongée tomberait sous 7 km/h
    hrl_record(&l, 155, 1180);
    TEST_ASSERT_EQUAL(1080, hrl_lookup(&l, 145));   // entre les deux
    TEST_ASSERT_TRUE(hrl_valid(&l));
}

// Mesures écartées : la pente est celle de la personne ; proches : la pente courante l'emporte.
static void test_learn_slope(void)
{
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 103, 710);    // séance du 2026-12-18 sur le T900D
    hrl_record(&l, 138, 1020);
    TEST_ASSERT_UINT16_WITHIN(20, 990, hrl_lookup(&l, 135));
    TEST_ASSERT_UINT16_WITHIN(20, 900, hrl_lookup(&l, 125));
    TEST_ASSERT_UINT16_WITHIN(20, 820, hrl_lookup(&l, 115));
    hrl_clear(&l);
    hrl_record(&l, 110, 800);    // 14 cs par bpm
    hrl_record(&l, 160, 1500);
    TEST_ASSERT_UINT16_WITHIN(20, 1150, hrl_lookup(&l, 135));
    TEST_ASSERT_UINT16_WITHIN(30, 1480, hrl_lookup(&l, 160));
    hrl_clear(&l);
    hrl_record(&l, 135, 1000);   // bruit : plus vite avec une FC plus basse
    hrl_record(&l, 139, 960);
    TEST_ASSERT_TRUE(hrl_lookup(&l, 150) > hrl_lookup(&l, 135));
}

// Séance du 2026-12-21 : mesures de 106 à 135 bpm, Seuil à 159 (tenu à la main entre 12,4 et 13,3 km/h).
static void test_learn_far(void)
{
    hrlearn_t l;
    TEST_ASSERT_TRUE(hrl_parse(&l, "106:800,110:812,117:823,125:947,135:1045"));
    TEST_ASSERT_UINT16_WITHIN(30, 1250, hrl_lookup(&l, 159));
    TEST_ASSERT_TRUE(hrl_parse(&l, "110:800,140:1400"));   // pente forte : 10 bpm par km/h au-delà de 155
    TEST_ASSERT_UINT16_WITHIN(10, 100, hrl_lookup(&l, 165) - hrl_lookup(&l, 155));
    TEST_ASSERT_TRUE(hrl_parse(&l, "100:550"));            // marche seulement : pas de vitesse de course
    TEST_ASSERT_EQUAL(0, hrl_lookup(&l, 159));
}

// Forme qui change : mêmes FC, 1 km/h de plus ; la droite monte peu à peu, voisines comprises.
static void test_learn_follows_form(void)
{
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 900);
    hrl_record(&l, 135, 1000);
    uint16_t v0 = hrl_lookup(&l, 130), n0 = l.cs[0];
    hrl_record(&l, 135, 1100);
    uint16_t v1 = hrl_lookup(&l, 130);
    TEST_ASSERT_TRUE(v1 > v0 && v1 < v0 + 50);      // une séance ne fait pas tout basculer
    TEST_ASSERT_TRUE(l.cs[0] > n0);
    for (int i = 0; i < 12; i++) hrl_record(&l, 135, 1100);
    TEST_ASSERT_UINT16_WITHIN(20, 1100, hrl_lookup(&l, 135));
}

// Marche et course ne se mélangent pas.
static void test_learn_walk_apart(void)
{
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 135, 1000);
    hrl_record(&l, 100, 550);
    TEST_ASSERT_EQUAL(1000, hrl_lookup(&l, 135));
    TEST_ASSERT_EQUAL(550, hrl_lookup(&l, 100));
    TEST_ASSERT_EQUAL(850, hrl_lookup(&l, 120));    // droite de course
    TEST_ASSERT_TRUE(hrl_valid(&l));
}

// Table écrite par la v0.1.9-35 (format 2) : profil et vitesses gardés, compteurs oubliés.
static void test_from_v2(void)
{
    profiles_v2_t o;
    memset(&o, 0, sizeof o);
    o.version = 2;
    o.n = 1;
    o.clock = 7;
    strcpy(o.p[0].id, "m-0a");
    strcpy(o.p[0].name, "Montre Seb");
    o.p[0].limit_cs = 1600;
    o.p[0].open_cs = 400;
    o.p[0].hr_min_cs = 400;
    o.p[0].hr_max_cs = 1800;
    o.p[0].used = 7;
    o.p[0].learn.n = 2;
    o.p[0].learn.bpm[0] = 117;
    o.p[0].learn.cs[0] = 800;
    o.p[0].learn.bpm[1] = 135;
    o.p[0].learn.cs[1] = 1020;
    o.p[0].learn.ok[1] = 2;
    profiles_t t;
    TEST_ASSERT_TRUE(sizeof(profiles_t) != sizeof(profiles_v2_t));   // la taille distingue les formats
    TEST_ASSERT_TRUE(prof_from_v2(&t, &o, sizeof o));
    TEST_ASSERT_TRUE(prof_valid(&t));
    TEST_ASSERT_EQUAL(PROF_VERSION, t.version);
    TEST_ASSERT_EQUAL_STRING("Montre Seb", t.p[0].name);
    TEST_ASSERT_EQUAL(1600, t.p[0].limit_cs);
    TEST_ASSERT_EQUAL(1800, t.p[0].hr_max_cs);
    TEST_ASSERT_EQUAL(7, t.p[0].used);
    TEST_ASSERT_EQUAL(1020, t.p[0].learn.cs[1]);
    TEST_ASSERT_EQUAL(117, t.p[0].learn.bpm[0]);
    TEST_ASSERT_FALSE(prof_from_v2(&t, &o, sizeof o - 4));
    o.version = 1;
    TEST_ASSERT_FALSE(prof_from_v2(&t, &o, sizeof o));
}

// Attente avant hausse : pas de hausse avant 3 min, baisse possible dès 90 s.
static void test_rise_hold(void)
{
    hrreg_params_t p = {125, 900, 400, 1800, HRL_RISE_MS};
    hrreg_t r;
    uint32_t t = 1000;
    hrreg_start(&r, &p, t);
    for (; t < 1000 + 179000; t += 1000) {
        hrreg_on_hr(&r, 115, t);
        TEST_ASSERT_EQUAL(900, hrreg_tick(&r, t));
    }
    for (; t < 1000 + 182000; t += 1000) {
        hrreg_on_hr(&r, 115, t);
        hrreg_tick(&r, t);
    }
    TEST_ASSERT_EQUAL(930, r.speed_cs);
    t = 1000;
    hrreg_start(&r, &p, t);
    for (; t < 1000 + 92000; t += 1000) {
        hrreg_on_hr(&r, 135, t);
        hrreg_tick(&r, t);
    }
    TEST_ASSERT_EQUAL(870, r.speed_cs);
}

// Palier à allure constante : mesure vers 3 min 30 si la FC est stable, une seule fois.
static bool steady(hrsteady_t *h, uint32_t *t, uint32_t dur, uint16_t cs, float b0, float per_min, uint32_t *at, uint8_t *bpm)
{
    bool got = false;
    uint32_t t0 = *t;
    for (; *t < t0 + dur; *t += 1000) {
        hrs_on_hr(h, (uint8_t)(b0 + per_min * (float)(*t - t0) / 60000.0f));
        if (hrs_tick(h, cs, *t, bpm)) {
            TEST_ASSERT_FALSE(got);
            got = true;
            *at = *t - t0;
        }
    }
    return got;
}

static void test_steady_measure(void)
{
    hrsteady_t h = {0};
    uint32_t t = 5000, at = 0;
    uint8_t bpm = 0;
    TEST_ASSERT_TRUE(steady(&h, &t, 600000, 710, 103, 0, &at, &bpm));
    TEST_ASSERT_EQUAL_UINT8(103, bpm);
    TEST_ASSERT_UINT32_WITHIN(2000, 210000, at);
    TEST_ASSERT_FALSE(steady(&h, &t, 180000, 800, 110, 0, &at, &bpm));   // palier de 3 min : trop court
    TEST_ASSERT_FALSE(steady(&h, &t, 420000, 900, 110, 5, &at, &bpm));   // la FC monte encore
    TEST_ASSERT_FALSE(steady(&h, &t, 420000, 1000, 0, 0, &at, &bpm));    // pas de FC
    TEST_ASSERT_FALSE(steady(&h, &t, 420000, 0, 130, 0, &at, &bpm));     // palier qui ne compte pas
}

static void test_learn_average_and_full(void)
{
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 135, 1000);
    hrl_record(&l, 136, 1040);   // même FC : 3/4 ancienne + 1/4 nouvelle
    TEST_ASSERT_EQUAL(1, l.n);
    TEST_ASSERT_UINT16_WITHIN(2, 1007, l.cs[0]);   // 1040 à 136 = 1030 à 135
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
    TEST_ASSERT_EQUAL(136, bpm);   // FC mesurée, pas la cible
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

static void test_hrl_parse(void)
{
    hrlearn_t l;
    TEST_ASSERT_TRUE(hrl_parse(&l, "125:800,135:980"));
    TEST_ASSERT_EQUAL(2, l.n);
    TEST_ASSERT_EQUAL_UINT16(980, l.cs[1]);
    TEST_ASSERT_TRUE(hrl_parse(&l, "117:800:0,135:1020:2"));   // sauvegarde de la v0.1.9-35
    TEST_ASSERT_EQUAL(1020, l.cs[1]);
    TEST_ASSERT_TRUE(hrl_parse(&l, "35:850,225:1500"));    // mêmes FC que hrl_record
    TEST_ASSERT_FALSE(hrl_parse(&l, "34:850"));
    TEST_ASSERT_FALSE(hrl_parse(&l, "381:850"));           // 381 = 125 + 256
    TEST_ASSERT_TRUE(hrl_parse(&l, ""));
    TEST_ASSERT_EQUAL(0, l.n);
    TEST_ASSERT_FALSE(hrl_parse(&l, "135:980,125:800"));   // pas croissantes
    TEST_ASSERT_EQUAL(0, l.n);
    TEST_ASSERT_FALSE(hrl_parse(&l, "125:80"));            // vitesse hors limites
    TEST_ASSERT_TRUE(hrl_parse(&l, "125:800,"));           // virgule finale tolérée
    TEST_ASSERT_FALSE(hrl_parse(&l, "125;800"));            // séparateur inconnu
}

static void test_parse_cs(void)
{
    uint16_t v = 7;
    TEST_ASSERT_TRUE(prof_parse_cs("", &v));
    TEST_ASSERT_EQUAL_UINT16(0, v);
    TEST_ASSERT_TRUE(prof_parse_cs("0", &v));
    TEST_ASSERT_EQUAL_UINT16(0, v);
    TEST_ASSERT_TRUE(prof_parse_cs("65535", &v));
    TEST_ASSERT_EQUAL_UINT16(65535, v);
    v = 7;
    TEST_ASSERT_FALSE(prof_parse_cs("65536", &v));
    TEST_ASSERT_FALSE(prof_parse_cs("0000000000065536", &v));
    TEST_ASSERT_FALSE(prof_parse_cs("00000000000", &v));   // la même, coupée à 11 caractères
    TEST_ASSERT_FALSE(prof_parse_cs("-1", &v));
    TEST_ASSERT_FALSE(prof_parse_cs("8 00", &v));
    TEST_ASSERT_EQUAL_UINT16(7, v);
}

static void test_listed(void)
{
    const char *a = "m-aaaaaaaaaaaaaaaa", *b = "m-bbbbbbbbbbbbbbbb";
    TEST_ASSERT_TRUE(prof_listed("m-aaaaaaaaaaaaaaaa", a));
    TEST_ASSERT_TRUE(prof_listed("m-aaaaaaaaaaaaaaaa,m-bbbbbbbbbbbbbbbb", b));
    TEST_ASSERT_FALSE(prof_listed("m-aaaaaaaaaaaaaaaa", b));
    TEST_ASSERT_FALSE(prof_listed("m-aaaaaaaaaaaaaaaaa", a));   // plus long
    TEST_ASSERT_FALSE(prof_listed("m-aaaa", a));
    TEST_ASSERT_FALSE(prof_listed("", a));
    TEST_ASSERT_FALSE(prof_listed(",,", ""));
}

// Mêmes étapes que edit et put sur la carte : décodage dans 12 octets, puis lecture du nombre.
static bool form_cs(const char *body, uint16_t *v)
{
    char s[12] = "";
    prof_form_get(body, "lim", s, sizeof s);
    return prof_parse_cs(s, v);
}

static void test_form_get(void)
{
    uint16_t v = 7;
    const char *bad[] = {"op=edit&lim=0%0065536&open=400", "op=put&lim=0%0065536&open=400", "op=edit&lim=%00",
                         "op=put&lim=0%zz65536", "op=edit&lim=0000000000065536"};
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) TEST_ASSERT_FALSE(form_cs(bad[i], &v));
    TEST_ASSERT_EQUAL_UINT16(7, v);
    TEST_ASSERT_TRUE(form_cs("op=edit&lim=%38%300&open=400", &v));
    TEST_ASSERT_EQUAL_UINT16(800, v);
    TEST_ASSERT_TRUE(form_cs("op=edit&open=400", &v));   // absente : limite du boîtier
    TEST_ASSERT_EQUAL_UINT16(0, v);
    char s[16];
    TEST_ASSERT_TRUE(prof_form_get("name=Ren%C3%A9+B&k=1", "name", s, sizeof s));
    TEST_ASSERT_EQUAL_STRING("Ren\xC3\xA9 B", s);
    TEST_ASSERT_FALSE(prof_form_get("name=x", "k", s, sizeof s));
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
    RUN_TEST(test_learn_slope);
    RUN_TEST(test_learn_far);
    RUN_TEST(test_learn_follows_form);
    RUN_TEST(test_learn_walk_apart);
    RUN_TEST(test_steady_measure);
    RUN_TEST(test_from_v2);
    RUN_TEST(test_rise_hold);
    RUN_TEST(test_learn_average_and_full);
    RUN_TEST(test_learnable_only_when_stable);
    RUN_TEST(test_hrl_parse);
    RUN_TEST(test_parse_cs);
    RUN_TEST(test_listed);
    RUN_TEST(test_form_get);
    return UNITY_END();
}
