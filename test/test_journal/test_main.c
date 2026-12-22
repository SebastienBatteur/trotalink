// Journal des séances (components/journal) sur une flash simulée : écrire ne fait que passer des bits à 0, seul
// l'effacement d'un secteur les remet à 1 (comme la flash NOR du relais).
#include <stdio.h>
#include <string.h>
#include <unity.h>
#include "journal.h"

#define NSEC 4
static uint8_t s_flash[NSEC * JR_SECTOR];
static int s_erases;
static int s_bad_read = -1;   // secteur illisible (-1 : aucun)
static bool s_no_erase, s_no_write;
static int s_cut_erases = -1;   // effacements avant une coupure de courant (-1 : jamais)

static bool f_read(void *c, uint32_t off, void *b, uint32_t n)
{
    (void)c;
    if (off + n > sizeof s_flash || (s_bad_read >= 0 && off / JR_SECTOR == (uint32_t)s_bad_read)) return false;
    memcpy(b, s_flash + off, n);
    return true;
}
static bool f_write(void *c, uint32_t off, const void *b, uint32_t n)
{
    (void)c;
    if (off + n > sizeof s_flash || s_no_write) return false;
    for (uint32_t i = 0; i < n; i++) s_flash[off + i] &= ((const uint8_t *)b)[i];
    return true;
}
static bool f_erase(void *c, uint32_t off)
{
    (void)c;
    if (s_no_erase) return false;
    if (s_cut_erases == 0) {   // courant coupé : plus rien ne s'écrit ni ne s'efface
        s_no_erase = s_no_write = true;
        return false;
    }
    if (s_cut_erases > 0) s_cut_erases--;
    memset(s_flash + off, 0xFF, JR_SECTOR);
    s_erases++;
    return true;
}
static const jr_flash_t F = {f_read, f_write, f_erase, NULL};
static journal_t j;

void setUp(void)
{
    memset(s_flash, 0xFF, sizeof s_flash);
    s_erases = 0;
    s_bad_read = -1;
    s_no_erase = s_no_write = false;
    s_cut_erases = -1;
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
}
void tearDown(void) {}

#define MAXR 8000
static jr_rec_t s_r[MAXR];
static int s_n;
static bool collect(const jr_rec_t *r, void *c)
{
    (void)c;
    if (s_n < MAXR) s_r[s_n++] = *r;
    return true;
}
static void read_all(void)
{
    s_n = 0;
    jr_iter(&j, collect, NULL);
}

static void test_basic(void)
{
    jr_segment(&j, 1000, 0, 1, "relais v1", true);
    jr_event(&j, 1500, "Tapis connecte");
    jr_point(&j, 3000, 400, 400, 80);
    jr_point(&j, 5000, 400, 400, 82);     // vitesse et consigne inchangées : 3 octets
    jr_point(&j, 7000, 450, 400, 85);
    jr_time(&j, 7400, 1766390000u);
    read_all();
    TEST_ASSERT_EQUAL(6, s_n);
    TEST_ASSERT_EQUAL(JR_SEG, s_r[0].type);
    TEST_ASSERT_EQUAL_STRING("relais v1", s_r[0].text);
    TEST_ASSERT_EQUAL_UINT32(1, s_r[0].seg);
    TEST_ASSERT_EQUAL(JR_EVT, s_r[1].type);
    TEST_ASSERT_EQUAL_UINT32(5, s_r[1].t);
    TEST_ASSERT_EQUAL_STRING("Tapis connecte", s_r[1].text);
    TEST_ASSERT_EQUAL(JR_PT, s_r[3].type);
    TEST_ASSERT_EQUAL_UINT32(40, s_r[3].t);
    TEST_ASSERT_EQUAL_UINT16(400, s_r[3].belt);
    TEST_ASSERT_EQUAL_UINT8(82, s_r[3].hr);
    TEST_ASSERT_EQUAL_UINT16(450, s_r[4].belt);
    TEST_ASSERT_EQUAL(JR_TIME, s_r[5].type);
    TEST_ASSERT_EQUAL_UINT32(64, s_r[5].t);
    TEST_ASSERT_EQUAL_UINT32(1766390000u, s_r[5].epoch);
    // En-tête 17 + SEG 2+8+9 + EVT 4+14 + PT 8 + HR 3 + PT 8 + TIME 7, plus 1 octet de validation par enregistrement
    TEST_ASSERT_EQUAL_UINT32(17 + 19 + 18 + 8 + 3 + 8 + 7 + 6, jr_used(&j));
}

// Départ d'une course : nouvelle séance seulement si l'actuelle a des points (armement puis départ = une séance).
static void test_segment_merge(void)
{
    jr_segment(&j, 0, 0, 0, "demarrage", true);
    jr_event(&j, 100, "Montre : arme");
    jr_segment(&j, 200, 0, 0, "course", false);   // rien de couru : même séance
    jr_point(&j, 2200, 1000, 1000, 120);
    jr_segment(&j, 9000, 0, 0, "course", false);
    jr_point(&j, 11000, 800, 800, 110);
    read_all();
    TEST_ASSERT_EQUAL(5, s_n);
    TEST_ASSERT_EQUAL_UINT32(1, s_r[2].seg);
    TEST_ASSERT_EQUAL(JR_SEG, s_r[3].type);
    TEST_ASSERT_EQUAL_UINT32(2, s_r[4].seg);
    TEST_ASSERT_EQUAL_UINT32(20, s_r[4].t);
}

// Redémarrage du relais : le journal reprend où il en était.
static void test_remount(void)
{
    jr_segment(&j, 0, 0, 0, "a", true);
    jr_point(&j, 2000, 1000, 1000, 120);
    jr_point(&j, 4000, 1000, 1000, 121);
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
    TEST_ASSERT_EQUAL_UINT32(1, j.seg);
    TEST_ASSERT_EQUAL_UINT32(40, j.seg_t);
    TEST_ASSERT_TRUE(j.seg_points);
    jr_segment(&j, 50, 0, 0, "b", true);
    jr_event(&j, 250, "x");
    read_all();
    TEST_ASSERT_EQUAL(5, s_n);
    TEST_ASSERT_EQUAL_UINT32(2, s_r[4].seg);
    TEST_ASSERT_EQUAL_UINT32(2, s_r[4].t);
    TEST_ASSERT_EQUAL_UINT8(121, s_r[2].hr);
}

// Plus de place : les plus anciens secteurs sont effacés ; la séance coupée garde son temps.
static void test_wrap(void)
{
    jr_segment(&j, 0, 0, 0, "longue", true);
    uint32_t t = 0;
    for (int i = 0; i < 6000; i++) {   // ~ 6000 × 3 octets > 4 secteurs
        t += 2000;
        jr_point(&j, t, (uint16_t)(i % 500 == 0 ? 1000 + i / 500 : 1000 + (i - i % 500) / 500), 1000, (uint8_t)(100 + i % 50));
    }
    read_all();
    TEST_ASSERT_TRUE(s_n > 3000);
    TEST_ASSERT_EQUAL(JR_PT, s_r[0].type);   // début (SEG) effacé
    TEST_ASSERT_EQUAL_UINT32(1, s_r[0].seg);
    TEST_ASSERT_EQUAL_UINT32(t / 100, s_r[s_n - 1].t);
    for (int i = 1; i < s_n; i++) TEST_ASSERT_EQUAL_UINT32(s_r[i - 1].t + 20, s_r[i].t);
    TEST_ASSERT_EQUAL_UINT8(100 + 5999 % 50, s_r[s_n - 1].hr);
    TEST_ASSERT_TRUE(jr_used(&j) <= NSEC * JR_SECTOR);
}

// Vitesse constante sur plusieurs secteurs : chaque point garde sa vitesse et sa consigne, même après effacement
// des plus anciens secteurs ou un secteur ouvert par un événement.
static void test_constant_speed_sectors(void)
{
    jr_segment(&j, 0, 0, 0, "longue", true);
    uint32_t t = 0;
    for (int i = 0; i < 6000; i++) {
        t += 2000;
        if (i % 700 == 0) jr_event(&j, t, "evenement assez long pour remplir le secteur un peu plus vite");
        jr_point(&j, t, 1000, 1050, (uint8_t)(100 + i % 50));
    }
    read_all();
    int pts = 0;
    for (int i = 0; i < s_n; i++) {
        if (s_r[i].type != JR_PT) continue;
        pts++;
        TEST_ASSERT_EQUAL_UINT16(1000, s_r[i].belt);
        TEST_ASSERT_EQUAL_UINT16(1050, s_r[i].cmd);
    }
    TEST_ASSERT_TRUE(pts > 3000);
}

// Écriture coupée (octets à moitié écrits) : au redémarrage, on repart dans un secteur neuf.
static void test_torn_write(void)
{
    jr_segment(&j, 0, 0, 0, "a", true);
    jr_event(&j, 100, "avant");
    uint32_t end = j.off;
    s_flash[j.head * JR_SECTOR + end] = 0x02;   // début d'un EVT, longueur jamais écrite (0xFF)
    s_flash[j.head * JR_SECTOR + end + 1] = 0x00;
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
    jr_event(&j, 200, "apres");
    read_all();
    TEST_ASSERT_EQUAL(3, s_n);
    TEST_ASSERT_EQUAL_STRING("avant", s_r[1].text);
    TEST_ASSERT_EQUAL_STRING("apres", s_r[2].text);
    TEST_ASSERT_EQUAL_UINT16(1, j.head);
}

// Plus de 6553,5 s sans rien : un GAP garde le temps juste.
static void test_gap_and_prepare(void)
{
    jr_segment(&j, 0, 0, 0, "a", true);
    jr_event(&j, 3 * 3600 * 1000u, "3 h plus tard");
    read_all();
    TEST_ASSERT_EQUAL(2, s_n);
    TEST_ASSERT_EQUAL_UINT32(3 * 36000u, s_r[1].t);
    s_flash[1 * JR_SECTOR + 100] = 0;   // secteur suivant sali : effacé d'avance
    int e = s_erases;
    jr_prepare(&j);
    TEST_ASSERT_EQUAL(e + 1, s_erases);
    jr_prepare(&j);
    TEST_ASSERT_EQUAL(e + 1, s_erases);   // déjà prêt
    jr_erase_all(&j);
    read_all();
    TEST_ASSERT_EQUAL(0, s_n);
    TEST_ASSERT_EQUAL_UINT32(0, jr_used(&j));
    jr_segment(&j, 0, 0, 0, "neuf", true);
    read_all();
    TEST_ASSERT_EQUAL(1, s_n);
}

// Texte trop long : coupé à JR_TEXT_MAX.
static void test_long_text(void)
{
    char t[300];
    memset(t, 'a', sizeof t - 1);
    t[sizeof t - 1] = 0;
    jr_segment(&j, 0, 0, 0, t, true);
    jr_event(&j, 100, t);
    read_all();
    TEST_ASSERT_EQUAL(2, s_n);
    TEST_ASSERT_EQUAL(JR_TEXT_MAX, (int)strlen(s_r[0].text));
    TEST_ASSERT_EQUAL(JR_TEXT_MAX, (int)strlen(s_r[1].text));
}

// Vitesse inchangée sur plusieurs secteurs : chaque secteur commence par un point complet, la vitesse relue reste juste.
static void test_sector_starts_with_full_point(void)
{
    jr_segment(&j, 0, 0, 0, "a", true);
    for (int i = 0; i < 1800; i++) jr_point(&j, (uint32_t)(i + 1) * 1000u, 1000, 1000, 120);
    read_all();
    TEST_ASSERT_TRUE(s_n > 1000);
    for (int i = 0; i < s_n; i++)
        if (s_r[i].type == JR_PT) {
            TEST_ASSERT_EQUAL_UINT16(1000, s_r[i].belt);
            TEST_ASSERT_EQUAL_UINT16(1000, s_r[i].cmd);
        }
}

// Point coupé après son 1er octet : pas de vitesse 655,35 km/h ni de FC 255 au redémarrage.
static void test_torn_point(void)
{
    jr_segment(&j, 0, 0, 0, "a", true);
    jr_point(&j, 1000, 800, 800, 120);
    uint32_t end = j.off;
    s_flash[j.head * JR_SECTOR + end] = JR_PT;
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
    jr_point(&j, 3000, 900, 900, 125);
    read_all();
    TEST_ASSERT_EQUAL(3, s_n);
    for (int i = 0; i < s_n; i++) TEST_ASSERT_TRUE(s_r[i].belt <= 900 && s_r[i].hr != 255);
    TEST_ASSERT_EQUAL_UINT16(900, s_r[2].belt);
}

// En-tête coupé (dernier octet jamais écrit) : secteur ignoré.
static void test_torn_header(void)
{
    jr_segment(&j, 0, 0, 0, "a", true);
    jr_event(&j, 100, "avant");
    uint8_t *h = s_flash + 1 * JR_SECTOR;   // secteur suivant : début d'en-tête seulement
    memcpy(h, s_flash, 12);
    h[4] = 9;
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
    TEST_ASSERT_EQUAL_UINT16(0, j.head);
    read_all();
    TEST_ASSERT_EQUAL(2, s_n);
}

// Flash illisible au démarrage : pas monté (jamais pris pour un journal vide).
static void test_read_error_not_empty(void)
{
    jr_segment(&j, 0, 0, 0, "a", true);
    s_bad_read = 0;
    TEST_ASSERT_FALSE(jr_mount(&j, &F, NSEC));
    jr_event(&j, 100, "rien");
    s_bad_read = -1;
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
    read_all();
    TEST_ASSERT_EQUAL(1, s_n);
    TEST_ASSERT_EQUAL_STRING("a", s_r[0].text);
}

// Effacement refusé : secteurs mis à zéro, rien ne revient ; ni effacement ni écriture : échec annoncé.
static void test_erase_failure(void)
{
    jr_segment(&j, 0, 0, 0, "a", true);
    jr_event(&j, 100, "secret");
    s_no_erase = true;
    TEST_ASSERT_TRUE(jr_erase_all(&j));
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
    read_all();
    TEST_ASSERT_EQUAL(0, s_n);
    s_no_erase = false;
    jr_segment(&j, 0, 0, 0, "b", true);
    s_no_erase = s_no_write = true;
    TEST_ASSERT_FALSE(jr_erase_all(&j));
    TEST_ASSERT_FALSE(j.ok);
}

// Octet de validation à moitié programmé (0xA7 au lieu de 0xA5) après un enregistrement ou un en-tête complet : refusé.
static void test_partial_validation_byte(void)
{
    jr_segment(&j, 0, 0, 0, "a", true);
    jr_point(&j, 1000, 800, 800, 120);
    uint8_t *p = s_flash + j.head * JR_SECTOR + j.off;
    const uint8_t pt[8] = {JR_PT, 10, 0, 0x00, 0x00, 0x00, 0x00, 0};   // point complet à 0 km/h
    memcpy(p, pt, sizeof pt);
    p[8] = 0xA7;
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
    read_all();
    TEST_ASSERT_EQUAL(2, s_n);
    TEST_ASSERT_EQUAL_UINT16(800, s_r[1].belt);
    // en-tête complet d'un secteur plus récent, validation à moitié programmée : secteur ignoré
    uint8_t *h = s_flash + 2 * JR_SECTOR;
    memcpy(h, s_flash + j.head * JR_SECTOR, JR_HDR);
    h[4] = 50;
    h[JR_HDR - 1] = 0xA7;
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
    TEST_ASSERT_TRUE(j.head != 2);
    read_all();
    TEST_ASSERT_EQUAL(2, s_n);
}

// Ouverture sans marque « journal de ce boîtier » : tout est effacé avant lecture. Effacement impossible : fermé,
// et une remise à zéro suivante efface vraiment (état gardé), jamais un succès sans rien effacer.
static void test_open_without_clean_mark(void)
{
    jr_segment(&j, 0, 0, 0, "ancien", true);
    jr_event(&j, 100, "secret");
    TEST_ASSERT_TRUE(jr_open(&j, &F, NSEC, true));   // marque présente : relu
    read_all();
    TEST_ASSERT_EQUAL(2, s_n);

    s_no_erase = s_no_write = true;                   // ni effacement ni mise à zéro
    TEST_ASSERT_FALSE(jr_open(&j, &F, NSEC, false));
    TEST_ASSERT_FALSE(j.ok);
    read_all();
    TEST_ASSERT_EQUAL(0, s_n);                        // rien servi
    jr_event(&j, 200, "rien");                        // rien écrit
    s_no_erase = s_no_write = false;
    int e = s_erases;
    TEST_ASSERT_TRUE(jr_erase_all(&j));               // 2e remise à zéro : efface pour de bon
    TEST_ASSERT_EQUAL(e + NSEC, s_erases);
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
    read_all();
    TEST_ASSERT_EQUAL(0, s_n);

    jr_segment(&j, 0, 0, 0, "nouveau", true);         // marque absente, effacement possible : vide puis utilisable
    TEST_ASSERT_TRUE(jr_open(&j, &F, NSEC, false));
    read_all();
    TEST_ASSERT_EQUAL(0, s_n);
    jr_segment(&j, 0, 0, 0, "apres", true);
    read_all();
    TEST_ASSERT_EQUAL(1, s_n);
}

// Remise à zéro : ordre et pannes. La marque est retirée avant l'effacement ; le journal n'est relisible que si la
// marque, le journal et les réglages ont tous résisté.
typedef struct {
    bool marked, unmark_ok, settings_ok;
    int order[3], n;
} fake_nvs_t;
static void note(fake_nvs_t *v, int k)   // étapes dans l'ordre, essais répétés comptés une fois
{
    if (v->n < 3 && (v->n == 0 || v->order[v->n - 1] != k)) v->order[v->n++] = k;
}
static bool r_unmark(void *c)
{
    fake_nvs_t *v = c;
    note(v, 1);
    if (v->unmark_ok) v->marked = false;
    return v->unmark_ok;
}
static bool r_erase(void *c)
{
    note(c, 2);
    return jr_erase_all(&j);
}
static bool r_settings(void *c)
{
    fake_nvs_t *v = c;
    note(v, 3);
    if (s_cut_erases == 0 && s_no_write) return false;   // courant coupé
    if (v->settings_ok) v->marked = false;
    return v->settings_ok;
}
// Après la remise à zéro : ce qu'un redémarrage relirait (jr_open avec la marque restée ou non).
static int boot_records(const fake_nvs_t *v)
{
    bool ok = jr_open(&j, &F, NSEC, v->marked);
    if (!ok) return 0;
    read_all();
    return s_n;
}
static void reset_case(bool unmark_ok, bool journal_ok, bool settings_ok, jr_reset_t want, const char *order,
                       int records_after)
{
    memset(s_flash, 0xFF, sizeof s_flash);
    s_no_erase = s_no_write = false;
    s_cut_erases = -1;
    TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
    jr_segment(&j, 0, 0, 0, "ancien", true);
    jr_event(&j, 100, "secret");
    fake_nvs_t v = {.marked = true, .unmark_ok = unmark_ok, .settings_ok = settings_ok};
    s_no_erase = s_no_write = !journal_ok;
    jr_reset_ops_t ops = {r_unmark, r_erase, r_settings, &v};
    TEST_ASSERT_EQUAL(want, jr_factory(&ops));
    char got[4] = {0};
    for (int i = 0; i < v.n; i++) got[i] = (char)('0' + v.order[i]);
    TEST_ASSERT_EQUAL_STRING(order, got);   // 1 marque, 2 journal, 3 NVS
    TEST_ASSERT_EQUAL(records_after, boot_records(&v));   // redémarrage, panne toujours là
    s_no_erase = s_no_write = false;
}
static void test_factory_reset_order(void)
{
    reset_case(true, true, true, JR_RESET_OK, "123", 0);
    reset_case(true, false, true, JR_RESET_JOURNAL_KEPT, "123", 0);    // journal en panne : plus marqué, rien relu
    reset_case(false, true, true, JR_RESET_OK, "132", 0);              // marque bloquée : NVS d'abord
    reset_case(false, false, true, JR_RESET_JOURNAL_KEPT, "132", 0);
    reset_case(true, false, false, JR_RESET_SETTINGS_KEPT, "123", 0);  // NVS en panne : pas de redémarrage
    reset_case(true, true, false, JR_RESET_SETTINGS_KEPT, "123", 0);
    reset_case(false, true, false, JR_RESET_UNSAFE, "13", 2);          // ni marque ni NVS : journal pas touché
    reset_case(false, false, false, JR_RESET_UNSAFE, "13", 2);
}

// Coupure de courant pendant l'effacement du journal (après 0 à NSEC secteurs), marque retirée ou NVS effacée
// avant : au redémarrage (courant revenu), rien d'ancien n'est relu.
static void test_factory_reset_power_cut(void)
{
    for (int unmark = 0; unmark < 2; unmark++)
        for (int cut = 0; cut <= NSEC; cut++) {
            memset(s_flash, 0xFF, sizeof s_flash);
            s_no_erase = s_no_write = false;
            s_cut_erases = -1;
            TEST_ASSERT_TRUE(jr_mount(&j, &F, NSEC));
            jr_segment(&j, 0, 0, 0, "ancien", true);
            for (int i = 0; i < 400; i++) jr_event(&j, 100u * (uint32_t)i, "secret de la seance d'avant");
            fake_nvs_t v = {.marked = true, .unmark_ok = unmark, .settings_ok = true};
            s_cut_erases = cut;
            jr_reset_ops_t ops = {r_unmark, r_erase, r_settings, &v};
            jr_factory(&ops);
            s_no_erase = s_no_write = false;   // courant revenu
            s_cut_erases = -1;
            if (cut < NSEC) TEST_ASSERT_FALSE(v.marked && unmark);   // coupé : la marque était déjà partie
            TEST_ASSERT_EQUAL(0, boot_records(&v));
        }
}

// Passage depuis la v0.3.1 : secteurs à l'ancien format « TLJ1 » (sans octet de validation). Ni relus ni pris pour un
// journal abîmé, avec ou sans la marque : écriture normale ensuite, rien d'ancien à la lecture.
static void test_old_format_ignored(void)
{
    for (int clean = 0; clean < 2; clean++) {
        memset(s_flash, 0xFF, sizeof s_flash);
        s_no_erase = s_no_write = false;
        s_cut_erases = -1;
        for (int sec = 0; sec < NSEC; sec++) {
            uint8_t *b = s_flash + sec * JR_SECTOR;
            memcpy(b, "TLJ1", 4);
            b[4] = (uint8_t)(sec + 1);   // seq
            memset(b + 16, 0x42, 200);   // anciens enregistrements
        }
        TEST_ASSERT_TRUE(jr_open(&j, &F, NSEC, clean));
        read_all();
        TEST_ASSERT_EQUAL(0, s_n);
        jr_segment(&j, 0, 0, 0, "neuf", true);
        jr_event(&j, 100, "apres mise a jour");
        read_all();
        TEST_ASSERT_EQUAL(2, s_n);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_basic);
    RUN_TEST(test_segment_merge);
    RUN_TEST(test_remount);
    RUN_TEST(test_wrap);
    RUN_TEST(test_constant_speed_sectors);
    RUN_TEST(test_torn_write);
    RUN_TEST(test_gap_and_prepare);
    RUN_TEST(test_long_text);
    RUN_TEST(test_sector_starts_with_full_point);
    RUN_TEST(test_torn_point);
    RUN_TEST(test_torn_header);
    RUN_TEST(test_read_error_not_empty);
    RUN_TEST(test_erase_failure);
    RUN_TEST(test_partial_validation_byte);
    RUN_TEST(test_open_without_clean_mark);
    RUN_TEST(test_factory_reset_order);
    RUN_TEST(test_factory_reset_power_cut);
    RUN_TEST(test_old_format_ignored);
    return UNITY_END();
}
