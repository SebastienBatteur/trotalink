#include <string.h>
#include <unity.h>
#include "watchfollow.h"

void setUp(void) {}
void tearDown(void) {}

static safety_t s;
static watchfollow_t w;
static wf_out_t o;
static uint32_t t;

static ws_msg_t msg(uint8_t timer, bool active, uint8_t idx, uint8_t type, uint16_t lo, uint16_t hi, uint16_t dur)
{
    ws_msg_t m;
    memset(&m, 0, sizeof m);
    m.timer = timer;
    m.workout_active = active;
    m.index = idx;
    m.cur.type = type;
    m.cur.dur_type = dur ? WS_D_TIME : WS_D_OPEN;
    m.cur.lo = lo;
    m.cur.hi = hi;
    m.cur.dur = dur;
    return m;
}

static void setup(bool auto_rearm)
{
    safety_init(&s, 1200);
    safety_set_range(&s, 100, 1800, 10);
    safety_resume(&s);
    wf_settings_t cfg = {400, 300, 1100, auto_rearm};
    wf_init(&w, &cfg);
    t = 0;
}

// Fait tourner jusqu'à `until`, retient le dernier envoi.
static void run(uint32_t until, bool *started, uint16_t *last_speed)
{
    for (; t < until; t += 100) {
        wf_tick(&w, &s, 0, 0, t, &o);
        if (o.cmd_start && started) *started = true;
        if (o.cmd_speed && last_speed) *last_speed = o.speed_cs;
    }
}

static void test_start_on_timer(void)
{
    setup(false);
    ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_SPEED, 1000, 1091, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    TEST_ASSERT_EQUAL(WF_ARMED, w.state);
    bool started = false;
    uint16_t sp = 0;
    run(10000, &started, &sp);
    TEST_ASSERT_FALSE(started);                // chrono pas lancé
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL(WF_STARTING, w.state);
    run(14900, &started, &sp);
    TEST_ASSERT_FALSE(started);
    TEST_ASSERT_TRUE(o.warning);
    run(15100, &started, &sp);
    TEST_ASSERT_TRUE(started);
    TEST_ASSERT_EQUAL_UINT16(1050, sp);        // milieu 10,00–10,91, arrondi au pas
    TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
}

// Armé avant tout message (champ pas encore connecté, code montre refusé) : un 1er message
// avec le chrono déjà lancé ne fait pas partir la bande ; il faut l'arrêt puis la relance.
static void test_first_msg_timer_running_needs_restart(void)
{
    setup(false);
    wf_arm(&w, t);
    ws_msg_t m = msg(WS_TIMER_ON, true, 0, WS_T_SPEED, 1000, 1091, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    bool started = false;
    run(10000, &started, NULL);
    TEST_ASSERT_FALSE(started);
    TEST_ASSERT_EQUAL(WF_ARMED, w.state);
    m.timer = WS_TIMER_STOPPED;
    wf_on_msg(&w, &m, 0, t, &o);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL(WF_STARTING, w.state);
}

// Étape 4 km/h de 180 s, puis 8 km/h : heure d'envoi de la hausse anticipée, mesurée depuis t0.
static uint32_t rise_after(uint32_t t0, uint32_t limit)
{
    for (; t < limit; t += 100) {
        wf_tick(&w, &s, 0, w.current_cs, t, &o);
        if (o.cmd_speed && o.speed_cs == 800) return t - t0;
    }
    return 0;
}

static ws_msg_t msg_4_then_8(uint8_t timer)
{
    ws_msg_t m = msg(timer, true, 0, WS_T_SPEED, 400, 400, 180);
    m.next_valid = true;
    m.next.type = WS_T_SPEED;
    m.next.lo = m.next.hi = 800;
    m.next.dur_type = WS_D_TIME;
    m.next.dur = 300;
    return m;
}

// Activité arrêtée pendant la 1re étape puis une autre lancée (2026-12-18) : le temps de la 1re ne compte plus.
// lost : le champ s'est déconnecté entre les deux et le chrono à zéro n'a pas été vu.
static void new_activity_same_step(bool lost)
{
    setup(true);
    ws_msg_t m = msg_4_then_8(WS_TIMER_OFF);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    for (; t < 79000; t += 100) {
        if (t % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, w.current_cs, t, &o);
    }
    m.timer = WS_TIMER_STOPPED;
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);                       // STOP de la page
    wf_on_msg(&w, &m, 0, t, &o);
    if (lost) {
        run(t + 20000, NULL, NULL);
        TEST_ASSERT_TRUE(w.lost);
    } else {
        m.timer = WS_TIMER_OFF;
        wf_on_msg(&w, &m, 0, t, &o);
        run(t + 5000, NULL, NULL);
    }
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    uint32_t t0 = t, sent = 0;
    while (!sent && t < t0 + 180000) {
        wf_on_msg(&w, &m, 0, t, &o);
        sent = rise_after(t0, t + 5000);
    }
    TEST_ASSERT_UINT32_WITHIN(1000, 169100, sent);   // 10,9 s avant la fin
}

static void test_new_activity_same_step(void) { new_activity_same_step(false); }
static void test_new_activity_same_step_lost(void) { new_activity_same_step(true); }

// Arrêt à la console, chrono de la montre toujours en marche : l'étape avance, la hausse reste à l'heure.
static void test_step_time_runs_while_suspended(void)
{
    setup(false);
    ws_msg_t m = msg_4_then_8(WS_TIMER_OFF);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    uint32_t t0 = t, sent = 0;
    while (!sent && t < t0 + 180000) {
        wf_on_msg(&w, &m, 0, t, &o);
        if (t == t0 + 60000) wf_on_console(&w, SEV_CONSOLE_STOP, 0, t);
        if (t == t0 + 80000) wf_on_console(&w, SEV_CONSOLE_START, 400, t);
        sent = rise_after(t0, t + 5000);
    }
    TEST_ASSERT_UINT32_WITHIN(1000, 169100, sent);
}

static void test_timer_already_running_needs_restart(void)
{
    setup(false);
    ws_msg_t m = msg(WS_TIMER_ON, true, 0, WS_T_SPEED, 500, 500, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    bool started = false;
    run(20000, &started, NULL);
    TEST_ASSERT_FALSE(started);
    m.timer = WS_TIMER_STOPPED;
    wf_on_msg(&w, &m, 0, t, &o);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    run(26000, &started, NULL);
    TEST_ASSERT_TRUE(started);
}

static void start_running(uint16_t lo)
{
    ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_SPEED, lo, lo, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    run(t + 5200, NULL, NULL);
    TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
}

// 3 → 6 km/h après 180 s : le temps de l'étape compte dès le lancement du chrono, alerte de
// départ comprise. Avance = 2 s + 3 / 0,45 ≈ 8,7 s : envoi vers 171 s après le lancement.
static void test_anticipation_counts_start_warning(void)
{
    setup(false);
    ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_SPEED, 300, 300, 180);
    m.next_valid = true;
    m.next.type = WS_T_SPEED;
    m.next.lo = m.next.hi = 600;
    m.next.dur_type = WS_D_TIME;
    m.next.dur = 180;
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    t = 1000;
    uint32_t t0 = t;
    wf_on_msg(&w, &m, 0, t, &o);
    uint32_t sent_at = 0;
    for (; t < t0 + 180000; t += 100) {
        if ((t - t0) % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);   // le champ envoie toutes les 5 s
        wf_tick(&w, &s, 0, 300, t, &o);
        if (o.cmd_speed && o.speed_cs == 600 && !sent_at) sent_at = t - t0;
    }
    TEST_ASSERT_TRUE(sent_at > 0);
    TEST_ASSERT_UINT32_WITHIN(1500, 171300, sent_at);
}

static void test_pause_resume_end(void)
{
    setup(false);
    start_running(500);
    ws_msg_t m = w.msg;
    m.timer = WS_TIMER_STOPPED;               // pause sur la montre = « arrêté »
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_TRUE(o.cmd_pause);
    TEST_ASSERT_EQUAL(WF_PAUSED, w.state);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL(WF_RESUMING, w.state);
    bool started = false;
    run(t + 5200, &started, NULL);
    TEST_ASSERT_TRUE(started);
    m.workout_active = false;                  // fin de l'entraînement
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_TRUE(o.cmd_stop);
    TEST_ASSERT_EQUAL(WF_DONE, w.state);
}

// Chrono lancé sans tapis : ni décompte ni départ. Le tapis arrive : rien ne part tant que le chrono n'a pas été
// arrêté puis relancé (2026-12-22 : décompte puis « départ annulé » à chaque appui sur Reprendre).
static void test_no_tm_refuses_start(void)
{
    setup(false);
    wf_set_tm(&w, false);
    ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_SPEED, 1000, 1091, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL(WF_ARMED, w.state);
    TEST_ASSERT_TRUE(w.no_tm);
    bool started = false;
    run(t + 3000, &started, NULL);
    TEST_ASSERT_FALSE(o.warning);              // pas de décompte
    wf_set_tm(&w, true);                       // le tapis se connecte, chrono toujours en marche
    run(t + 10000, &started, NULL);
    TEST_ASSERT_FALSE(started);
    TEST_ASSERT_FALSE(o.warning);
    TEST_ASSERT_TRUE(w.no_tm);                 // message : pause puis reprise
    m.timer = WS_TIMER_STOPPED;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_FALSE(w.no_tm);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL(WF_STARTING, w.state);
    run(t + 5200, &started, NULL);
    TEST_ASSERT_TRUE(started);
    TEST_ASSERT_FALSE(w.no_tm);
}

// Tapis perdu pendant le décompte de départ : rien ne part, de nouveau armé, chrono à relancer.
static void test_no_tm_during_countdown(void)
{
    setup(false);
    ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_SPEED, 1000, 1091, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL(WF_STARTING, w.state);
    bool started = false;
    run(t + 2000, &started, NULL);
    wf_set_tm(&w, false);
    run(t + 6000, &started, NULL);
    TEST_ASSERT_FALSE(started);
    TEST_ASSERT_FALSE(o.warning);
    TEST_ASSERT_EQUAL(WF_ARMED, w.state);
    TEST_ASSERT_TRUE(w.no_tm);
    wf_set_tm(&w, true);
    run(t + 6000, &started, NULL);
    TEST_ASSERT_FALSE(started);
}

// Reprise : chrono relancé sans tapis (pause montre), puis bouton Reprendre refusé après une coupure.
static void test_no_tm_resume(void)
{
    setup(false);
    start_running(500);
    ws_msg_t m = w.msg;
    m.timer = WS_TIMER_STOPPED;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL(WF_PAUSED, w.state);
    wf_set_tm(&w, false);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL(WF_PAUSED, w.state);     // pas de décompte de reprise
    TEST_ASSERT_TRUE(w.no_tm);
    wf_set_tm(&w, true);
    bool started = false;
    run(t + 8000, &started, NULL);
    TEST_ASSERT_FALSE(started);
    m.timer = WS_TIMER_STOPPED;
    wf_on_msg(&w, &m, 0, t, &o);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL(WF_RESUMING, w.state);
    run(t + 5200, &started, NULL);
    TEST_ASSERT_TRUE(started);

    // Liaison perdue en marche : suspendu ; Reprendre refusé tant que le tapis n'est pas prêt.
    wf_on_link_lost(&w, t);
    wf_set_tm(&w, false);
    TEST_ASSERT_EQUAL(WF_SUSPENDED, w.state);
    TEST_ASSERT_FALSE(wf_resume_user(&w, t));
    TEST_ASSERT_EQUAL(WF_SUSPENDED, w.state);
    TEST_ASSERT_TRUE(w.no_tm);
    m = w.msg;                                 // pause puis reprise sur la montre, toujours sans tapis
    m.timer = WS_TIMER_STOPPED;
    wf_on_msg(&w, &m, 0, t, &o);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL(WF_SUSPENDED, w.state);
    TEST_ASSERT_TRUE(w.no_tm);
    wf_set_tm(&w, true);
    TEST_ASSERT_TRUE(wf_resume_user(&w, t));
    TEST_ASSERT_EQUAL(WF_RESUMING, w.state);
}

// Refus « tapis non connecté » oublié quand le tapis revient et repart à la console, ou quand le suivi est coupé.
static void test_no_tm_cleared(void)
{
    setup(false);
    start_running(500);
    wf_on_link_lost(&w, t);
    wf_set_tm(&w, false);
    TEST_ASSERT_FALSE(wf_resume_user(&w, t));
    TEST_ASSERT_TRUE(w.no_tm);
    wf_set_tm(&w, true);
    wf_on_console(&w, SEV_CONSOLE_START, 500, t);
    TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
    TEST_ASSERT_FALSE(w.no_tm);

    wf_on_link_lost(&w, t);
    wf_set_tm(&w, false);
    TEST_ASSERT_FALSE(wf_resume_user(&w, t));
    TEST_ASSERT_TRUE(w.no_tm);
    wf_disarm(&w);
    TEST_ASSERT_FALSE(w.no_tm);
}

static void test_auto_rearm(void)
{
    setup(true);
    start_running(500);
    ws_msg_t m = w.msg;
    m.workout_active = false;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_TRUE(o.cmd_stop);
    TEST_ASSERT_EQUAL(WF_ARMED, w.state);
    TEST_ASSERT_TRUE(w.need_timer_off);        // chrono toujours en marche : pas de relance
}

static void test_step_changes_and_hr(void)
{
    setup(false);
    start_running(500);
    uint16_t sp = 0;
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_SPEED, 450, 450, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    run(t + 300, NULL, &sp);
    TEST_ASSERT_EQUAL_UINT16(450, sp);          // baisse immédiate
    m = msg(WS_TIMER_ON, true, 2, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_TRUE(w.hr_step);
    TEST_ASSERT_EQUAL_UINT8(125, w.hr.p.target_bpm);
    sp = 0;
    run(t + 5000, NULL, &sp);
    TEST_ASSERT_EQUAL_UINT16(0, sp);            // maintien : rien d'envoyé
    m = msg(WS_TIMER_ON, true, 3, WS_T_NONE, 0, 0, 0);
    wf_on_msg(&w, &m, 0, t, &o);
    run(t + 3000, NULL, &sp);
    TEST_ASSERT_EQUAL_UINT16(0, sp);            // sans cible : vitesse gardée
}

// Profil : vitesse apprise pour 125 bpm (8 km/h) utilisée au départ de l'étape FC, avec l'alerte de
// 5 s (hausse de 3 km/h) ; FC tenue 6 min puis changement d'étape : vitesse retenue.
static void test_learned_start_and_record(void)
{
    setup(false);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 800);
    wf_set_learn(&w, &l);
    start_running(500);
    wf_on_hr(&w, 110, t);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL_UINT16(800, w.hr.speed_cs);
    bool warned = false;
    uint16_t sp = 0;
    uint32_t t0 = t, sent_at = 0;
    for (; t < t0 + 8000; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, 110, t);
        wf_tick(&w, &s, 0, 500, t, &o);
        if (o.warning) warned = true;
        if (o.cmd_speed && !sent_at) {
            sp = o.speed_cs;
            sent_at = t - t0;
        }
    }
    TEST_ASSERT_TRUE(warned);
    TEST_ASSERT_EQUAL_UINT16(800, sp);
    TEST_ASSERT_TRUE(sent_at >= 5000);
    TEST_ASSERT_FALSE(w.learn_dirty);
    // FC dans la zone morte pendant 6 min
    for (uint32_t e = t + 360000; t < e; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, 126, t);
        if (t % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, 800, t, &o);
    }
    m = msg(WS_TIMER_ON, true, 2, WS_T_SPEED, 600, 600, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_TRUE(w.learn_dirty);
    TEST_ASSERT_EQUAL_UINT8(126, w.learned_bpm);
    TEST_ASSERT_EQUAL_UINT16(800, hrl_lookup(&w.learn, 125));
}

// Récupération 120 s à `cur` km/h puis étape FC 130–140 (vitesse apprise `learnt`) : instant et vitesse
// du 1er envoi avant le changement d'étape (0 = aucun), début de l'alerte, envois dans les 10 s après.
// FC reçue chaque seconde jusqu'à s_hr_until (ms depuis le lancement du chrono).
static uint32_t s_hr_until = UINT32_MAX;

static void recovery_then_hr(uint16_t cur, uint16_t learnt, bool no_learn, uint32_t *sent_at, uint16_t *sp,
                             uint32_t *warn_at, int *after)
{
    setup(false);
    wf_settings_t c = w.cfg;
    c.no_learn = no_learn;
    wf_set_settings(&w, &c);
    hrlearn_t l;
    hrl_clear(&l);
    if (learnt) hrl_record(&l, 135, learnt);
    wf_set_learn(&w, &l);
    ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_SPEED, cur, cur, 120);
    m.next_valid = true;
    m.next.type = WS_T_HR;
    m.next.lo = 130;
    m.next.hi = 140;
    m.next.dur_type = WS_D_TIME;
    m.next.dur = 300;
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    run(1000, NULL, NULL);   // horloge à jour avant le lancement du chrono
    m.timer = WS_TIMER_ON;
    uint32_t t0 = t;
    wf_on_msg(&w, &m, 0, t, &o);
    *sent_at = *warn_at = 0;
    *sp = 0;
    *after = 0;
    for (; t < t0 + 120000; t += 100) {
        if (t % 1000 == 0 && t - t0 < s_hr_until) wf_on_hr(&w, 110, t);
        if ((t - t0) % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, cur, t, &o);
        if (t - t0 < 6000) continue;   // départ de la bande
        if (o.warning && !*warn_at) *warn_at = t - t0;
        if (o.cmd_speed && !*sent_at) {
            *sent_at = t - t0;
            *sp = o.speed_cs;
        }
    }
    m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 130, 140, 300);
    wf_on_msg(&w, &m, 0, t, &o);
    for (uint32_t e = t + 10000; t < e; t += 100) {
        if (t % 1000 == 0 && t - t0 < s_hr_until) wf_on_hr(&w, 110, t);
        wf_tick(&w, &s, 0, cur, t, &o);
        if (o.cmd_speed) (*after)++;
    }
}

// Vu sur le T900D le 2026-12-18 : 6 → 10,2 km/h envoyé 5 s après le changement d'étape. Avance =
// 2 s + 4,2 / 0,45 ≈ 11,3 s : envoi vers 108,7 s, alerte complète de 5 s avant.
static void test_learned_hr_step_anticipated(void)
{
    uint32_t sent, warn;
    uint16_t sp;
    int after;
    recovery_then_hr(600, 1020, false, &sent, &sp, &warn, &after);
    TEST_ASSERT_UINT32_WITHIN(500, 108700, sent);
    TEST_ASSERT_EQUAL_UINT16(1020, sp);
    TEST_ASSERT_TRUE(warn > 0 && sent - warn >= 5000);
    TEST_ASSERT_EQUAL_INT(0, after);            // déjà à la bonne consigne : rien de plus
    TEST_ASSERT_EQUAL_UINT16(1020, w.hr.speed_cs);
    // Borne « Cible FC : vitesse max » (11 km/h ici) : même vitesse avant et après le changement.
    recovery_then_hr(600, 1150, false, &sent, &sp, &warn, &after);
    TEST_ASSERT_EQUAL_UINT16(1100, sp);
    TEST_ASSERT_EQUAL_INT(0, after);
}

static void test_learned_hr_step_not_anticipated(void)
{
    uint32_t sent, warn;
    uint16_t sp;
    int after;
    recovery_then_hr(600, 1020, true, &sent, &sp, &warn, &after);   // réglage décoché
    TEST_ASSERT_EQUAL_UINT32(0, sent);
    TEST_ASSERT_EQUAL_UINT32(0, warn);
    TEST_ASSERT_EQUAL_INT(0, after);
    recovery_then_hr(600, 0, false, &sent, &sp, &warn, &after);     // rien d'appris
    TEST_ASSERT_EQUAL_UINT32(0, sent);
    recovery_then_hr(900, 800, false, &sent, &sp, &warn, &after);   // baisse : au changement d'étape
    TEST_ASSERT_EQUAL_UINT32(0, sent);
    TEST_ASSERT_EQUAL_INT(1, after);
}

// Règle de sécurité : sans FC depuis 5 s, la bande ne va pas vers la vitesse apprise (remarque de Copilot sur
// la demande de fusion 2). L'alerte en cours est abandonnée ; la hausse est annoncée à nouveau au retour de la FC.
static void test_learned_rise_needs_hr(void)
{
    uint32_t sent, warn;
    uint16_t sp;
    int after;
    s_hr_until = 0;                                  // jamais de FC
    recovery_then_hr(600, 1020, false, &sent, &sp, &warn, &after);
    TEST_ASSERT_EQUAL_UINT32(0, sent);
    TEST_ASSERT_EQUAL_UINT32(0, warn);
    TEST_ASSERT_EQUAL_INT(0, after);
    s_hr_until = 100000;                             // FC perdue juste avant l'alerte (vers 103,7 s)
    recovery_then_hr(600, 1020, false, &sent, &sp, &warn, &after);
    TEST_ASSERT_TRUE(warn > 0);
    TEST_ASSERT_EQUAL_UINT32(0, sent);
    TEST_ASSERT_EQUAL_INT(0, after);
    s_hr_until = UINT32_MAX;
    // Étape FC en cours, bande toujours à 6 km/h : la FC revient, 5 s d'alerte puis la vitesse apprise.
    TEST_ASSERT_EQUAL_UINT16(600, w.current_cs);
    uint32_t t0 = t;
    for (; t < t0 + 7000; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, 110, t);
        wf_tick(&w, &s, 0, 600, t, &o);
        if (o.cmd_speed) {
            TEST_ASSERT_EQUAL_UINT16(1020, o.speed_cs);
            TEST_ASSERT_TRUE(t - t0 >= 5000);
            after++;
        }
    }
    TEST_ASSERT_EQUAL_INT(1, after);
    TEST_ASSERT_EQUAL_UINT16(1020, w.lrn_cs);        // attente de 3 min et correction gardées
    TEST_ASSERT_EQUAL_UINT32(HRL_RISE_MS, w.hr.p.rise_hold_ms);
}

// Même règle au départ : sans FC, la bande part à la vitesse « étape ouverte » (4 km/h). FC arrivée pendant
// l'alerte de départ : la vitesse annoncée monte, 5 s complètes à nouveau.
static void test_learned_first_step_needs_hr(void)
{
    for (int with_hr = 0; with_hr < 2; with_hr++) {
        setup(false);
        hrlearn_t l;
        hrl_clear(&l);
        hrl_record(&l, 125, 900);
        wf_set_learn(&w, &l);
        ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_HR, 120, 130, 600);
        wf_on_msg(&w, &m, 0, t, &o);
        wf_arm(&w, t);
        run(1000, NULL, NULL);
        m.timer = WS_TIMER_ON;
        wf_on_msg(&w, &m, 0, t, &o);
        uint32_t t0 = t, started = 0;
        uint16_t sp = 0;
        for (; t < t0 + 12000 && !started; t += 100) {
            if (with_hr && t - t0 >= 4000 && t % 1000 == 0) wf_on_hr(&w, 90, t);
            wf_tick(&w, &s, 0, 0, t, &o);
            if (o.cmd_start) {
                started = t - t0;
                sp = o.speed_cs;
            }
        }
        TEST_ASSERT_EQUAL_UINT16(with_hr ? 900 : 400, sp);
        TEST_ASSERT_TRUE(with_hr ? started >= 9000 : started < 5500);
        sp = 0;
        run(t + 4000, NULL, &sp);
        TEST_ASSERT_EQUAL_UINT16(0, sp);
    }
}

// Étape FC de `ms` à 125 bpm, vitesse apprise 9 km/h, FC `bpm` ; s'arrête avant la fin de l'étape.
static void hr_run(uint8_t bpm, uint32_t ms)
{
    setup(false);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 900);
    wf_set_learn(&w, &l);
    start_running(900);
    wf_on_hr(&w, bpm, t);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    for (uint32_t e = t + ms; t < e; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, bpm, t);
        if (t % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, w.current_cs, t, &o);
    }
}

// Le temps en pause ne compte pas dans la durée d'une étape FC : 2 min 30 puis 5 min de pause, rien à retenir ;
// 6 min puis pause et fin : la mesure reste bonne.
static void test_pause_not_learned(void)
{
    uint32_t len[2] = {150000, 360000};
    for (int i = 0; i < 2; i++) {
        hr_run(125, len[i]);
        ws_msg_t m = w.msg;
        m.timer = WS_TIMER_STOPPED;
        wf_on_msg(&w, &m, 0, t, &o);
        run(t + 300000, NULL, NULL);
        TEST_ASSERT_FALSE(w.learn_dirty);
        m.timer = WS_TIMER_OFF;
        wf_on_msg(&w, &m, 0, t, &o);
        TEST_ASSERT_EQUAL(i == 1, w.learn_dirty);
    }
    // Stop puis Start à la console : les moyennes d'avant ne valent plus.
    hr_run(125, 360000);
    wf_on_console(&w, SEV_CONSOLE_STOP, 0, t);
    run(t + 60000, NULL, NULL);
    wf_on_console(&w, SEV_CONSOLE_START, 100, t);
    ws_msg_t m = msg(WS_TIMER_ON, true, 2, WS_T_SPEED, 600, 600, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_FALSE(w.learn_dirty);
}

// Pause après 30 s d'une étape partie d'une vitesse apprise : il reste 2 min 30 d'attente avant une hausse.
static void test_resume_keeps_rise_hold(void)
{
    hr_run(115, 30000);
    ws_msg_t m = w.msg;
    m.timer = WS_TIMER_STOPPED;
    wf_on_msg(&w, &m, 0, t, &o);
    run(t + 20000, NULL, NULL);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    run(t + 5200, NULL, NULL);
    TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
    TEST_ASSERT_UINT32_WITHIN(500, 150000, w.hr.p.rise_hold_ms);
    TEST_ASSERT_UINT32_WITHIN(500, 570000, w.hr.p.gentle_ms);
    uint32_t t0 = t;
    for (; t < t0 + 200000; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, 115, t);
        if (t % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, w.current_cs, t, &o);
        if (t < t0 + 145000) TEST_ASSERT_EQUAL_UINT16(900, w.hr.speed_cs);
    }
    TEST_ASSERT_TRUE(w.hr.speed_cs > 900);
}

// Case décochée entre la réception de la 1re étape et le départ : vitesse « étape ouverte ».
static void test_learning_off_before_start(void)
{
    setup(false);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 900);
    wf_set_learn(&w, &l);
    ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    wf_settings_t c = w.cfg;
    c.no_learn = true;
    wf_set_settings(&w, &c);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    uint16_t sp = 0;
    for (uint32_t e = t + 5200; t < e; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, 90, t);
        wf_tick(&w, &s, 0, 0, t, &o);
        if (o.cmd_speed) sp = o.speed_cs;
    }
    TEST_ASSERT_EQUAL_UINT16(400, sp);
    TEST_ASSERT_EQUAL_UINT16(0, w.lrn_cs);
}

// FC coupée 10 s avant la fin de l'étape, puis autre montre : rien n'est retenu.
static void test_stale_or_foreign_not_learned(void)
{
    hr_run(125, 360000);
    run(t + 10000, NULL, NULL);
    ws_msg_t m = msg(WS_TIMER_ON, true, 2, WS_T_SPEED, 600, 600, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_FALSE(w.learn_dirty);
    hr_run(125, 360000);
    wf_forget_measures(&w, t);
    TEST_ASSERT_EQUAL_UINT16(900, w.hr.speed_cs);    // la bande ne bouge pas
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_FALSE(w.learn_dirty);
}

// FC → FC : la montre change la cible, puis l'index 1 s après. L'étape finie garde sa cible (125 bpm), et le
// changement d'index ne recommence pas l'étape.
static void test_target_changes_before_index(void)
{
    hr_run(130, 250000);                             // 5 bpm au-dessus : mesurée par hrreg_settled
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 140, 150, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_TRUE(w.learn_dirty);
    TEST_ASSERT_EQUAL_UINT8(125, w.learned_bpm);
    TEST_ASSERT_TRUE(w.learned_cs <= 900);
    TEST_ASSERT_EQUAL_UINT8(145, w.hr.p.target_bpm);
    uint32_t id = w.step_id;
    run(t + 1000, NULL, NULL);
    m.index = 2;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL_UINT32(id, w.step_id);
    // Étape suivante identique, bien plus tard : c'est une vraie nouvelle étape.
    run(t + 10000, NULL, NULL);
    m.index = 3;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL_UINT32(id + 1, w.step_id);
}

// Étape d'allure de 5 min, FC stable : une mesure, gardée pour la droite ; rien en côte ni décoché.
static void speed_step(uint16_t cs, int16_t incline, bool no_learn)
{
    setup(false);
    wf_settings_t c = w.cfg;
    c.no_learn = no_learn;
    wf_set_settings(&w, &c);
    wf_set_incline(&w, incline);
    start_running(cs);
    for (uint32_t e = t + 300000; t < e; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, 120, t);
        if (t % 5000 == 0) {
            ws_msg_t m = w.msg;
            wf_on_msg(&w, &m, 0, t, &o);
        }
        wf_tick(&w, &s, 0, cs, t, &o);
        TEST_ASSERT_FALSE(o.cmd_speed);            // mesurer ne change jamais la vitesse
    }
}

static void test_speed_step_measured(void)
{
    speed_step(850, 0, false);
    TEST_ASSERT_TRUE(w.learn_dirty);
    TEST_ASSERT_EQUAL(1, w.learn.n);
    TEST_ASSERT_EQUAL_UINT8(120, w.learned_bpm);
    TEST_ASSERT_EQUAL_UINT16(850, w.learned_cs);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL_UINT16(900, w.hr.speed_cs);  // 125 bpm : +5 bpm, +0,5 km/h
    TEST_ASSERT_EQUAL_UINT8(125, w.lrn_bpm);
    speed_step(850, 30, false);                    // 3 % : pas à plat
    TEST_ASSERT_FALSE(w.learn_dirty);
    speed_step(850, 0, true);                      // réglage décoché
    TEST_ASSERT_FALSE(w.learn_dirty);
    speed_step(500, 0, false);                     // marche
    TEST_ASSERT_FALSE(w.learn_dirty);
}

// Étapes FC répétées parties d'une vitesse apprise : la droite se corrige à chaque fin d'étape.
static uint8_t s_idx;

static void hr_section(uint8_t bpm, uint32_t ms)
{
    s_idx++;
    ws_msg_t m = msg(WS_TIMER_ON, true, s_idx, WS_T_SPEED, 600, 600, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    for (uint32_t e = t + 60000; t < e; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, bpm, t);
        if (t % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, 600, t, &o);
    }
    s_idx++;
    m = msg(WS_TIMER_ON, true, s_idx, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    w.learn_dirty = false;
    for (uint32_t e = t + ms; t < e; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, bpm, t);
        if (t % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, w.current_cs, t, &o);
    }
    s_idx++;
    m = msg(WS_TIMER_ON, true, s_idx, WS_T_SPEED, 600, 600, 60);
    wf_on_msg(&w, &m, 0, t, &o);
}

static void test_learned_start_corrected(void)
{
    setup(false);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 900);
    wf_set_learn(&w, &l);
    s_idx = 0;
    start_running(600);
    hr_section(126, 240000);                        // bon départ : la droite bouge à peine
    TEST_ASSERT_TRUE(w.learn_dirty);
    TEST_ASSERT_UINT16_WITHIN(10, 900, hrl_lookup(&w.learn, 125));
    TEST_ASSERT_EQUAL_UINT32(HRL_RISE_MS, w.hr.p.rise_hold_ms);
    hr_section(126, 120000);                        // étape trop courte : rien
    TEST_ASSERT_FALSE(w.learn_dirty);
    hr_section(140, 240000);                        // FC bien trop haute : la prochaine partira moins vite
    uint16_t v1 = hrl_lookup(&w.learn, 125);
    TEST_ASSERT_TRUE(v1 < 880);
    hr_section(140, 240000);
    uint16_t v2 = hrl_lookup(&w.learn, 125);
    TEST_ASSERT_TRUE(v2 < v1 && v2 >= HRL_RUN_CS);
}

// Entraînement qui commence par une étape FC à vitesse apprise : le départ de la bande garde l'attente de
// 3 min avant une hausse et la correction en fin d'étape (remarque de Codex sur la demande de fusion 2).
static void test_learned_first_step_keeps_hold(void)
{
    setup(false);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 900);
    wf_set_learn(&w, &l);
    ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    run(1000, NULL, NULL);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    bool started = false;
    uint16_t sp = 0;
    run(3000, &started, &sp);
    wf_on_hr(&w, 90, t);                                // FC vue pendant l'alerte : 5 s à nouveau
    run(6000, &started, &sp);
    TEST_ASSERT_FALSE(started);
    wf_on_hr(&w, 90, t);
    run(8200, &started, &sp);
    TEST_ASSERT_TRUE(started);
    TEST_ASSERT_EQUAL_UINT16(900, sp);
    TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
    uint32_t t0 = t;
    for (; t < t0 + 260000; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, 115, t);        // sous la cible : la régulation voudrait monter
        if (t % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, w.current_cs, t, &o);
        if (t < t0 + 175000) TEST_ASSERT_EQUAL_UINT16(900, w.hr.speed_cs);
    }
    TEST_ASSERT_TRUE(w.hr.speed_cs > 900);              // puis elle monte
    TEST_ASSERT_EQUAL_UINT16(900, w.lrn_cs);
    w.learn_dirty = false;
    m = msg(WS_TIMER_ON, true, 1, WS_T_SPEED, 600, 600, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_TRUE(w.learn_dirty);                    // droite corrigée à la fin de l'étape
}

// Continue l'étape FC de hr_run pendant ms, FC bpm.
static void hr_more(uint8_t bpm, uint32_t ms)
{
    ws_msg_t m = w.msg;
    for (uint32_t e = t + ms; t < e; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, bpm, t);
        if (t % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, w.current_cs, t, &o);
    }
}

static void end_hr_step(void)
{
    w.learn_dirty = false;
    ws_msg_t m = msg(WS_TIMER_ON, true, 2, WS_T_SPEED, 600, 600, 60);
    wf_on_msg(&w, &m, 0, t, &o);
}

// Étape de plus de 20 min : mesure entre la 10e et la 20e minute, la fatigue de la fin ne compte pas.
static void test_long_step_measured_early(void)
{
    hr_run(125, 1210000);                               // 9,0 km/h tenus 20 min
    hr_more(130, 600000);                               // puis la dérive : la bande ralentit
    hr_more(125, 300000);
    TEST_ASSERT_TRUE(w.current_cs < 800);
    end_hr_step();
    TEST_ASSERT_TRUE(w.learn_dirty);
    TEST_ASSERT_EQUAL_UINT8(125, w.learned_bpm);
    TEST_ASSERT_EQUAL_UINT16(900, w.learned_cs);
    // La fin en côte n'y change rien : la mesure date d'avant.
    hr_run(125, 1210000);
    wf_set_incline(&w, 40);
    hr_more(130, 300000);
    end_hr_step();
    TEST_ASSERT_TRUE(w.learn_dirty);
    TEST_ASSERT_EQUAL_UINT16(900, w.learned_cs);
}

// Moins de 20 min : la fin de l'étape, comme avant.
static void test_shorter_step_measured_at_end(void)
{
    hr_run(125, 660000);
    hr_more(130, 240000);
    hr_more(125, 240000);
    uint16_t v = w.current_cs;
    TEST_ASSERT_TRUE(v < 900);
    end_hr_step();
    TEST_ASSERT_TRUE(w.learn_dirty);
    TEST_ASSERT_EQUAL_UINT16(v, w.learned_cs);
}

// Étape longue sans mesure valable au milieu (en côte) : la fin de l'étape, comme avant.
static void test_long_step_without_middle(void)
{
    hr_run(125, 300000);
    wf_set_incline(&w, 40);
    hr_more(125, 960000);
    wf_set_incline(&w, 0);
    hr_more(130, 240000);
    hr_more(125, 240000);
    uint16_t v = w.current_cs;
    end_hr_step();
    TEST_ASSERT_TRUE(w.learn_dirty);
    TEST_ASSERT_EQUAL_UINT16(v, w.learned_cs);
}

// Seules les périodes commencées après la 10e minute comptent : 9 ne suffisent pas, 10 suffisent.
static void test_long_step_window_edge(void)
{
    hr_run(125, 875000);
    TEST_ASSERT_EQUAL(9, w.mid_n);
    wf_set_incline(&w, 40);
    hr_more(125, 340000);
    wf_set_incline(&w, 0);
    hr_more(130, 240000);
    hr_more(125, 240000);
    uint16_t v = w.current_cs;
    TEST_ASSERT_TRUE(v < 900);
    end_hr_step();
    TEST_ASSERT_EQUAL_UINT16(v, w.learned_cs);          // fin de l'étape
    hr_run(125, 905000);
    TEST_ASSERT_EQUAL(10, w.mid_n);
    wf_set_incline(&w, 40);
    hr_more(125, 310000);
    wf_set_incline(&w, 0);
    hr_more(130, 240000);
    hr_more(125, 240000);
    end_hr_step();
    TEST_ASSERT_EQUAL_UINT16(900, w.learned_cs);        // mesure du milieu
}

// Pause tard dans l'étape : la mesure du milieu reste, et la fin de l'entraînement ne l'enregistre qu'une fois.
static void test_long_step_keeps_middle_after_pause(void)
{
    hr_run(125, 1210000);
    ws_msg_t m = w.msg;
    m.timer = WS_TIMER_STOPPED;
    wf_on_msg(&w, &m, 0, t, &o);
    run(t + 60000, NULL, NULL);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    run(t + 5200, NULL, NULL);
    TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
    hr_more(130, 300000);
    w.learn_dirty = false;
    m.timer = WS_TIMER_OFF;
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_TRUE(w.learn_dirty);
    TEST_ASSERT_EQUAL_UINT16(900, w.learned_cs);
    end_hr_step();
    TEST_ASSERT_FALSE(w.learn_dirty);
}

// Autre montre ou nouvelle activité : la mesure du milieu de la précédente est oubliée.
static void test_long_step_middle_forgotten(void)
{
    hr_run(125, 1210000);
    wf_forget_measures(&w, t);
    TEST_ASSERT_EQUAL_UINT8(0, w.mid_n);
    end_hr_step();
    TEST_ASSERT_FALSE(w.learn_dirty);
    hr_run(125, 1210000);
    TEST_ASSERT_TRUE(w.mid_n >= HRL_LONG_MIN_N);
    wf_change_watch(&w);
    TEST_ASSERT_EQUAL_UINT8(0, w.mid_n);
    hr_run(125, 1210000);
    ws_msg_t m = w.msg;
    m.timer = WS_TIMER_OFF;
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    run(t + 200, NULL, NULL);
    TEST_ASSERT_EQUAL_UINT8(0, w.mid_n);
    TEST_ASSERT_EQUAL_UINT32(0, w.hr_run_ms);
}

// Limite plus basse que la vitesse voulue par la FC : rien n'est appris.
static void test_capped_not_learned(void)
{
    uint16_t want[2] = {900, 830};                      // y compris pour 0,3 km/h au-dessus de la limite
    for (int i = 0; i < 2; i++) {
        setup(false);
        safety_set_user_limit(&s, 800);
        hrlearn_t l;
        hrl_clear(&l);
        hrl_record(&l, 125, want[i]);
        wf_set_learn(&w, &l);
        s_idx = 0;
        start_running(600);
        hr_section(125, 360000);
        TEST_ASSERT_FALSE(w.learn_dirty);
        TEST_ASSERT_EQUAL_UINT16(want[i], w.learn.cs[0]);
    }
}

// Case « Vitesse de départ apprise » décochée : ni lecture ni enregistrement.
static void test_learn_switched_off(void)
{
    setup(false);
    wf_settings_t c = w.cfg;
    c.no_learn = true;
    wf_set_settings(&w, &c);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 800);
    wf_set_learn(&w, &l);
    start_running(500);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL_UINT16(500, w.hr.speed_cs);
    TEST_ASSERT_EQUAL_UINT8(0, w.lrn_bpm);
    for (uint32_t e = t + 360000; t < e; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, 126, t);
        if (t % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, 500, t, &o);
    }
    m = msg(WS_TIMER_ON, true, 2, WS_T_SPEED, 600, 600, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_FALSE(w.learn_dirty);
}

// Sans vitesse apprise, l'étape FC part de la vitesse du moment (comportement d'avant).
static void test_no_learn_keeps_current(void)
{
    setup(false);
    start_running(500);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_EQUAL_UINT16(500, w.hr.speed_cs);
}

static void test_console_suspends_and_lost(void)
{
    setup(false);
    start_running(500);
    wf_on_console(&w, SEV_CONSOLE_SPEED, 510, t);
    TEST_ASSERT_EQUAL(WF_SUSPENDED, w.state);
    uint16_t sp = 0;
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_SPEED, 700, 700, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    run(t + 10000, NULL, &sp);
    TEST_ASSERT_EQUAL_UINT16(0, sp);            // suspendu : rien
    wf_on_console(&w, SEV_CONSOLE_START, 100, t);
    TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
    bool warned = false;
    for (uint32_t end = t + 6000; t < end; t += 100) {
        wf_tick(&w, &s, 0, 0, t, &o);
        if (o.warning) warned = true;
        if (o.cmd_speed) sp = o.speed_cs;
    }
    TEST_ASSERT_TRUE(warned);                   // hausse 1 -> 7 annoncée
    TEST_ASSERT_EQUAL_UINT16(700, sp);
    // plus de message pendant 16 s : vitesse gardée
    m = msg(WS_TIMER_ON, true, 2, WS_T_SPEED, 300, 300, 60);
    wf_on_msg(&w, &m, 0, t, &o);
    uint32_t last = t;
    sp = 0;
    run(t + 200, NULL, &sp);
    TEST_ASSERT_EQUAL_UINT16(300, sp);
    run(last + 16000, NULL, NULL);
    TEST_ASSERT_TRUE(w.lost);
}

// Clé retirée 60 s, chrono de la montre en marche : le temps de l'étape continue, la reprise reste possible.
static void test_key_then_console_start(void)
{
    setup(false);
    start_running(800);
    uint32_t el = w.step_elapsed_ms;
    wf_on_console(&w, SEV_SAFETY_KEY, 800, t);
    ws_msg_t m = msg(WS_TIMER_ON, true, 0, WS_T_SPEED, 800, 800, 600);
    for (int i = 0; i < 12; i++) {
        if (i == 6) wf_on_console(&w, SEV_CONSOLE_STOP, 0, t);   // clé remise
        wf_on_msg(&w, &m, 0, t, &o);
        run(t + 5000, NULL, NULL);
    }
    TEST_ASSERT_EQUAL(WF_SUSPENDED, w.state);
    TEST_ASSERT_UINT32_WITHIN(200, 60000, w.step_elapsed_ms - el);
    wf_on_console(&w, SEV_CONSOLE_START, 0, t);
    TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
    uint16_t sp = 0;
    run(t + 5200, NULL, &sp);
    TEST_ASSERT_EQUAL_UINT16(800, sp);
}

static void test_free_run(void)
{
    setup(false);
    ws_msg_t m = msg(WS_TIMER_OFF, false, 0, 0, 0, 0, 0);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    uint16_t sp = 0;
    bool started = false;
    run(t + 5200, &started, &sp);
    TEST_ASSERT_TRUE(started);
    TEST_ASSERT_EQUAL_UINT16(400, sp);
    TEST_ASSERT_EQUAL(WF_FREE, w.state);
    wf_on_console(&w, SEV_CONSOLE_SPEED, 800, t);
    TEST_ASSERT_EQUAL(WF_FREE, w.state);        // la console a la main
}

static void tick_for(uint32_t ms, uint8_t bpm, uint16_t *sp)
{
    for (uint32_t e = t + ms; t < e; t += 100) {
        if (bpm && t % 1000 == 0) wf_on_hr(&w, bpm, t);
        if (t % 5000 == 0) wf_on_msg(&w, &w.msg, 0, t, &o);
        wf_tick(&w, &s, 0, w.current_cs, t, &o);
        if (o.cmd_speed) *sp = o.speed_cs;
    }
}

// Étape FC bloquée par la limite (9 km/h voulus, 8 permis) : limite relevée sans FC récente, la bande reste à
// 8 ; la hausse attend la FC et ses 5 s d'alerte. Pareil si la bande s'arrête puis repart entre-temps.
static void test_no_rise_without_hr_when_limit_raised(void)
{
    for (int k = 0; k < 3; k++) {
        setup(false);
        safety_set_user_limit(&s, 800);
        hrlearn_t l;
        hrl_clear(&l);
        hrl_record(&l, 125, 900);
        wf_set_learn(&w, &l);
        start_running(800);
        wf_on_hr(&w, 110, t);
        ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
        wf_on_msg(&w, &m, 0, t, &o);
        uint16_t sp = 0;
        tick_for(10000, 110, &sp);
        tick_for(8000, 0, &sp);                  // FC perdue
        TEST_ASSERT_EQUAL_UINT16(0, sp);
        if (k == 1) {                            // pause au chrono, limite relevée pendant la pause
            m.timer = WS_TIMER_STOPPED;
            wf_on_msg(&w, &m, 0, t, &o);
        } else if (k == 2) {                     // Stop à la console
            wf_on_console(&w, SEV_CONSOLE_STOP, 0, t);
        }
        safety_set_user_limit(&s, 1200);
        if (k == 1) {
            m.timer = WS_TIMER_ON;
            wf_on_msg(&w, &m, 0, t, &o);
        } else if (k == 2) {
            wf_on_console(&w, SEV_CONSOLE_START, 100, t);
        }
        tick_for(20000, 0, &sp);
        TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
        TEST_ASSERT_EQUAL_UINT16(k ? 800 : 0, sp);   // reprise : retour à 8, pas plus
        TEST_ASSERT_EQUAL_UINT16(800, w.current_cs);
        if (k == 0) {
            tick_for(4000, 110, &sp);
            TEST_ASSERT_EQUAL_UINT16(0, sp);         // alerte de 5 s
            tick_for(3000, 110, &sp);
            TEST_ASSERT_EQUAL_UINT16(900, sp);
        }
    }
}

// Limite abaissée : appliquée tout de suite à une étape sans cible, et même si les étapes sont perdues.
// Relevée ensuite, la bande ne remonte pas seule. Suspendu : rien n'est envoyé.
static void test_lower_limit_applies_to_held_speed(void)
{
    for (int lost = 0; lost < 2; lost++) {
        setup(false);
        start_running(1000);
        ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_NONE, 0, 0, 0);
        wf_on_msg(&w, &m, 0, t, &o);
        uint16_t sp = 0;
        run(t + (lost ? 16000 : 1000), NULL, &sp);
        TEST_ASSERT_EQUAL(lost, w.lost);
        TEST_ASSERT_EQUAL_UINT16(0, sp);
        safety_set_user_limit(&s, 600);
        run(t + 200, NULL, &sp);
        TEST_ASSERT_EQUAL_UINT16(600, sp);
        safety_set_user_limit(&s, 1200);
        sp = 0;
        wf_on_msg(&w, &m, 0, t, &o);
        run(t + 8000, NULL, &sp);
        TEST_ASSERT_EQUAL_UINT16(0, sp);
        wf_on_console(&w, SEV_CONSOLE_SPEED, 590, t);
        safety_set_user_limit(&s, 400);
        run(t + 1000, NULL, &sp);
        TEST_ASSERT_EQUAL_UINT16(0, sp);
    }
}

// Hausse annoncée avec une FC récente, FC perdue pendant les 5 s d'alerte : rien n'est envoyé, ni pendant
// l'étape FC, ni à l'étape sans cible qui suit. Elle repart, annoncée à nouveau, quand la FC revient.
static void test_announced_rise_cancelled_without_hr(void)
{
    for (int k = 0; k < 2; k++) {
        setup(false);
        safety_set_user_limit(&s, 800);
        hrlearn_t l;
        hrl_clear(&l);
        hrl_record(&l, 125, 900);
        wf_set_learn(&w, &l);
        start_running(800);
        wf_on_hr(&w, 110, t);
        ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
        wf_on_msg(&w, &m, 0, t, &o);
        uint16_t sp = 0;
        tick_for(10000, 110, &sp);
        tick_for(3000, 0, &sp);                  // dernière FC il y a 3 s : encore récente
        safety_set_user_limit(&s, 1200);
        tick_for(1000, 0, &sp);
        TEST_ASSERT_TRUE(o.warning);
        TEST_ASSERT_EQUAL_UINT16(900, o.warning_cs);
        if (k == 1) {
            m = msg(WS_TIMER_ON, true, 2, WS_T_NONE, 0, 0, 0);
            wf_on_msg(&w, &m, 0, t, &o);
        }
        tick_for(15000, 0, &sp);
        TEST_ASSERT_FALSE(o.warning);
        TEST_ASSERT_EQUAL_UINT16(0, sp);
        if (k == 1) continue;
        tick_for(4000, 110, &sp);
        TEST_ASSERT_EQUAL_UINT16(0, sp);
        tick_for(3000, 110, &sp);
        TEST_ASSERT_EQUAL_UINT16(900, sp);
    }
}

// Borne « FC max » abaissée pendant une étape FC : baisse tout de suite. Relevée, la bande ne remonte pas seule.
static void test_hr_bounds_apply_to_running_step(void)
{
    setup(false);
    start_running(1000);
    wf_on_hr(&w, 125, t);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    uint16_t sp = 0;
    tick_for(40000, 125, &sp);
    TEST_ASSERT_EQUAL_UINT16(0, sp);
    wf_settings_t c = w.cfg;
    c.hr_max_cs = 800;
    wf_set_settings(&w, &c);
    tick_for(200, 125, &sp);
    TEST_ASSERT_EQUAL_UINT16(800, sp);
    c.hr_max_cs = 1100;
    wf_set_settings(&w, &c);
    sp = 0;
    tick_for(20000, 125, &sp);
    TEST_ASSERT_EQUAL_UINT16(0, sp);
    // Suspendu par un geste à la console : rien n'est envoyé.
    wf_on_console(&w, SEV_CONSOLE_SPEED, 810, t);
    c.hr_max_cs = 600;
    wf_set_settings(&w, &c);
    tick_for(2000, 125, &sp);
    TEST_ASSERT_EQUAL_UINT16(0, sp);
}

// Même borne abaissée après l'envoi anticipé de la vitesse d'une étape FC.
static void test_hr_bounds_apply_to_presend(void)
{
    uint32_t sent, warn;
    uint16_t sp;
    int after;
    setup(false);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 135, 1020);
    wf_set_learn(&w, &l);
    start_running(600);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_SPEED, 600, 600, 60);
    m.next_valid = true;
    m.next.type = WS_T_HR;
    m.next.lo = 130;
    m.next.hi = 140;
    wf_on_msg(&w, &m, 0, t, &o);
    sent = warn = 0;
    sp = 0;
    after = 0;
    for (uint32_t e = t + 59000; t < e && !sent; t += 100) {
        if (t % 1000 == 0) wf_on_hr(&w, 110, t);
        if (t % 5000 == 0) wf_on_msg(&w, &m, 0, t, &o);
        wf_tick(&w, &s, 0, 600, t, &o);
        if (o.warning) warn = t;
        if (o.cmd_speed) sent = t, sp = o.speed_cs;
    }
    TEST_ASSERT_TRUE(warn && sent);
    TEST_ASSERT_EQUAL_UINT16(1020, sp);
    wf_settings_t c = w.cfg;
    c.hr_max_cs = 800;
    wf_set_settings(&w, &c);
    for (uint32_t e = t + 1000; t < e; t += 100) {
        wf_tick(&w, &s, 0, 1000, t, &o);
        if (o.cmd_speed) after++, sp = o.speed_cs;
    }
    TEST_ASSERT_EQUAL_INT(1, after);
    TEST_ASSERT_EQUAL_UINT16(800, sp);
}

// Comme tick_for, mais la montre n'envoie plus rien.
static int silence(uint32_t ms, uint8_t bpm, uint16_t *sp)
{
    int sent = 0;
    for (uint32_t e = t + ms; t < e; t += 100) {
        if (bpm && t % 1000 == 0) wf_on_hr(&w, bpm, t);
        wf_tick(&w, &s, 0, w.current_cs, t, &o);
        if (o.cmd_speed) sent++, *sp = o.speed_cs;
    }
    return sent;
}

// « FC max » abaissée pendant que la montre n'envoie plus d'étapes : après une hausse anticipée (k = 0) et
// pendant une étape FC (k = 1).
static void test_hr_max_applies_when_lost(void)
{
    for (int k = 0; k < 2; k++) {
        setup(false);
        hrlearn_t l;
        hrl_clear(&l);
        hrl_record(&l, 135, 1020);
        wf_set_learn(&w, &l);
        start_running(600);
        wf_on_hr(&w, 110, t);
        ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_SPEED, 600, 600, 60);
        m.next_valid = true;
        m.next.type = WS_T_HR;
        m.next.lo = 130;
        m.next.hi = 140;
        if (k == 1) m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 130, 140, 600);
        wf_on_msg(&w, &m, 0, t, &o);
        uint16_t sp = 0;
        for (uint32_t e = t + 59000; t < e && sp != 1020;) tick_for(100, 110, &sp);
        TEST_ASSERT_EQUAL_UINT16(1020, sp);
        TEST_ASSERT_EQUAL_INT(0, silence(16000, 110, &sp));
        TEST_ASSERT_TRUE(w.lost);
        wf_settings_t c = w.cfg;
        c.hr_max_cs = 800;
        wf_set_settings(&w, &c);
        TEST_ASSERT_EQUAL_INT(1, silence(5000, 110, &sp));
        TEST_ASSERT_EQUAL_UINT16(800, sp);
        if (k == 1) continue;
        c.hr_max_cs = 500;               // pas sous la vitesse de l'étape en cours
        wf_set_settings(&w, &c);
        TEST_ASSERT_EQUAL_INT(1, silence(5000, 110, &sp));
        TEST_ASSERT_EQUAL_UINT16(600, sp);
    }
}

// Alerte commencée juste avant que les étapes se perdent : à leur retour, 5 s complètes à nouveau.
static void test_warning_restarts_after_lost(void)
{
    setup(false);
    safety_set_user_limit(&s, 600);
    start_running(600);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_SPEED, 1000, 1000, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    uint16_t sp = 0;
    silence(13000, 0, &sp);
    safety_set_user_limit(&s, 1200);
    silence(1000, 0, &sp);
    TEST_ASSERT_TRUE(o.warning);
    silence(30000, 0, &sp);
    TEST_ASSERT_TRUE(w.lost);
    wf_on_msg(&w, &m, 0, t, &o);
    tick_for(4500, 0, &sp);
    TEST_ASSERT_EQUAL_UINT16(0, sp);
    TEST_ASSERT_TRUE(o.warning);
    tick_for(1000, 0, &sp);
    TEST_ASSERT_EQUAL_UINT16(1000, sp);
}

// Montée pendant une coupure des étapes : la mesure à allure stable recommence.
static void test_steady_restarts_after_lost(void)
{
    setup(false);
    start_running(900);
    uint16_t sp = 0;
    tick_for(185000, 130, &sp);
    silence(25000, 130, &sp);
    TEST_ASSERT_TRUE(w.lost);
    wf_set_incline(&w, 50);
    silence(5000, 130, &sp);
    wf_set_incline(&w, 0);
    silence(10000, 130, &sp);
    wf_on_msg(&w, &w.msg, 0, t, &o);
    tick_for(100000, 130, &sp);
    TEST_ASSERT_FALSE(w.learn_dirty);
    tick_for(150000, 130, &sp);
    TEST_ASSERT_TRUE(w.learn_dirty);
}

// Autre montre pendant une hausse annoncée : annulée, vitesse gardée. Même étape reçue de la nouvelle : sa propre
// vitesse apprise, après une FC récente et 5 s d'alerte.
static void test_change_watch_forgets_step(void)
{
    setup(false);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 1000);
    wf_set_learn(&w, &l);
    start_running(600);
    wf_on_hr(&w, 110, t);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    uint16_t sp = 0;
    tick_for(3000, 110, &sp);
    TEST_ASSERT_TRUE(o.warning);
    hrl_clear(&l);
    hrl_record(&l, 125, 800);
    wf_set_learn(&w, &l);
    wf_change_watch(&w);
    TEST_ASSERT_EQUAL_INT(0, silence(8000, 110, &sp));
    TEST_ASSERT_FALSE(o.warning);
    TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
    wf_change_watch(&w);                         // FC de la précédente : ne compte plus
    wf_on_msg(&w, &m, 0, t, &o);
    tick_for(4000, 0, &sp);
    TEST_ASSERT_FALSE(o.warning);
    TEST_ASSERT_EQUAL_UINT16(0, sp);
    tick_for(4500, 110, &sp);
    TEST_ASSERT_TRUE(o.warning);
    TEST_ASSERT_EQUAL_UINT16(0, sp);
    tick_for(2000, 110, &sp);
    TEST_ASSERT_EQUAL_UINT16(800, sp);
}

// Autre montre : la hausse de la précédente n'est pas partie (file vidée). Vitesse du moment corrigée, et la
// même vitesse demandée par la nouvelle est annoncée 5 s.
static void test_change_watch_unsent_rise(void)
{
    setup(false);
    start_running(1000);
    wf_change_watch(&w);
    wf_set_sent(&w, 600);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_SPEED, 1000, 1000, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    uint16_t sp = 0;
    tick_for(4500, 0, &sp);
    TEST_ASSERT_TRUE(o.warning);
    TEST_ASSERT_EQUAL_UINT16(0, sp);
    tick_for(1500, 0, &sp);
    TEST_ASSERT_EQUAL_UINT16(1000, sp);
}

// Autre montre entre l'ordre de départ et la 1re vitesse : tapis encore à 0, la bande part à la vitesse minimale et
// la vitesse de la nouvelle montre est annoncée 5 s.
static void test_change_watch_between_start_and_speed(void)
{
    setup(false);
    start_running(1000);
    wf_change_watch(&w);
    TEST_ASSERT_EQUAL_UINT16(100, wf_check_switch(&w, 1000, 0, 100));
    TEST_ASSERT_EQUAL_UINT16(100, wf_check_switch(&w, 1000, 0, 0));   // plage annoncée à partir de 0
    TEST_ASSERT_EQUAL_UINT16(600, wf_check_switch(&w, 1000, 600, 100));
    TEST_ASSERT_EQUAL_UINT16(500, wf_check_switch(&w, 500, 600, 100));
    wf_set_sent(&w, 100);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_SPEED, 600, 600, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    uint16_t sp = 0;
    tick_for(4500, 0, &sp);
    TEST_ASSERT_TRUE(o.warning);
    TEST_ASSERT_EQUAL_UINT16(0, sp);
    tick_for(1500, 0, &sp);
    TEST_ASSERT_EQUAL_UINT16(600, sp);
}

// Hausse due à la FC restée dans la file : revérifiée à l'envoi. Sans FC récente, vitesse d'avant, puis hausse
// annoncée à nouveau quand la FC revient. Une hausse d'allure ne dépend pas de la FC.
static void test_queued_hr_rise_needs_hr(void)
{
    setup(false);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 1000);
    wf_set_learn(&w, &l);
    start_running(600);
    TEST_ASSERT_EQUAL_UINT16(600, wf_check_hr(&w, 600, t + 60000));
    wf_on_hr(&w, 110, t);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    uint16_t sp = 0;
    tick_for(6000, 110, &sp);
    TEST_ASSERT_EQUAL_UINT16(1000, sp);
    TEST_ASSERT_EQUAL_UINT16(1000, wf_check_hr(&w, 1000, t));
    TEST_ASSERT_EQUAL_UINT16(600, wf_check_hr(&w, 1000, t + 7000));
    wf_set_sent(&w, 600);
    sp = 0;
    silence(8000, 0, &sp);
    tick_for(4000, 110, &sp);
    TEST_ASSERT_TRUE(o.warning);
    TEST_ASSERT_TRUE(sp <= 600);
    tick_for(2500, 110, &sp);
    TEST_ASSERT_EQUAL_UINT16(1000, sp);
}

// Borne « FC max » plus basse que la vitesse voulue (vu le 2026-12-18 : 8 km/h, 105 bpm pour une cible de 125 ;
// 10 km/h retenus à 20 bpm de la mesure) : rien n'est appris.
static void test_hr_max_not_learned(void)
{
    setup(false);
    wf_settings_t cfg = {400, 400, 800, false};
    wf_set_settings(&w, &cfg);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 920);
    wf_set_learn(&w, &l);
    start_running(600);
    wf_on_hr(&w, 95, t);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 300);
    wf_on_msg(&w, &m, 0, t, &o);
    uint16_t sp = 0;
    tick_for(300000, 105, &sp);
    TEST_ASSERT_EQUAL_UINT16(800, sp);
    m = msg(WS_TIMER_ON, true, 2, WS_T_SPEED, 400, 400, 240);
    wf_on_msg(&w, &m, 0, t, &o);
    TEST_ASSERT_FALSE(w.learn_dirty);
}

// Limite abaissée puis relevée pendant que la consigne attendait dans la file (envoyée à 6 au lieu de 8) : la
// hausse est annoncée à nouveau, au lieu de rester à 6.
static void test_capped_at_send(void)
{
    setup(false);
    start_running(800);
    TEST_ASSERT_EQUAL_UINT16(800, w.current_cs);
    wf_set_capped(&w, 600);
    uint16_t sp = 0;
    tick_for(4000, 110, &sp);
    TEST_ASSERT_TRUE(o.warning);
    TEST_ASSERT_EQUAL_UINT16(0, sp);
    tick_for(2000, 110, &sp);
    TEST_ASSERT_EQUAL_UINT16(800, sp);
}

// FC vieille de plus de 24,8 jours : la différence signée se retourne, elle ne redevient pas récente.
static void test_very_old_hr_is_stale(void)
{
    setup(false);
    hrlearn_t l;
    hrl_clear(&l);
    hrl_record(&l, 125, 1000);
    wf_set_learn(&w, &l);
    start_running(600);
    wf_on_hr(&w, 110, t);
    ws_msg_t m = msg(WS_TIMER_ON, true, 1, WS_T_HR, 120, 130, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    uint16_t sp = 0;
    tick_for(6000, 110, &sp);
    TEST_ASSERT_EQUAL_UINT16(1000, sp);
    TEST_ASSERT_EQUAL_UINT16(1000, wf_check_hr(&w, 1000, t - 200));   // FC notée juste après l'heure lue
    TEST_ASSERT_EQUAL_UINT16(600, wf_check_hr(&w, 1000, t + 2147483648u));
}

// Autre montre dont le chrono tourne déjà : ni départ, ni reprise, tant qu'il n'a pas été vu arrêté.
static void test_change_watch_running_timer(void)
{
    for (int k = 0; k < 4; k++) {                // 0 armé, 1 alerte de départ, 2 en pause, 3 alerte de reprise
        setup(false);
        ws_msg_t on = msg(WS_TIMER_ON, true, 0, WS_T_SPEED, 600, 600, 600), off = on;
        off.timer = WS_TIMER_STOPPED;
        wf_on_msg(&w, &off, 0, t, &o);
        wf_arm(&w, t);
        if (k) wf_on_msg(&w, &on, 0, t, &o);
        if (k > 1) {
            run(t + 6000, NULL, NULL);
            wf_on_msg(&w, &off, 0, t, &o);
            TEST_ASSERT_EQUAL(WF_PAUSED, w.state);
        }
        if (k == 3) wf_on_msg(&w, &on, 0, t, &o);
        wf_change_watch(&w);
        bool started = false;
        wf_on_msg(&w, &on, 0, t, &o);
        run(t + 8000, &started, NULL);
        TEST_ASSERT_FALSE(started);
        TEST_ASSERT_EQUAL(k < 2 ? WF_ARMED : WF_PAUSED, w.state);
        wf_on_msg(&w, &off, 0, t, &o);
        wf_on_msg(&w, &on, 0, t, &o);
        run(t + 6000, &started, NULL);
        TEST_ASSERT_TRUE(started);
    }
}

// Alerte, puis départ envoyé ; la FC et les étapes continuent d'arriver.
static void run_hr(uint32_t ms, uint8_t bpm, ws_msg_t *m, uint32_t *warned, uint32_t *sent)
{
    for (uint32_t end = t + ms; t < end; t += 100) {
        if (bpm && t % 1000 == 0) wf_on_hr(&w, bpm, t);
        if (t % 5000 == 0) wf_on_msg(&w, m, 0, t, &o);
        wf_tick(&w, &s, 0, w.current_cs, t, &o);
        if (o.warning && warned) *warned += 100;
        if (o.cmd_speed && sent && !*sent) *sent = t;
    }
}

// Départ abandonné par la carte principale (tapis pas prêt), puis Start à la console : la bande est à 1 km/h,
// l'étape suivante à 6 km/h s'annonce 5 s avant.
static void test_aborted_start_then_console(void)
{
    setup(false);
    ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_SPEED, 800, 800, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    bool started = false;
    run(6000, &started, NULL);
    TEST_ASSERT_TRUE(started);
    wf_on_link_lost(&w, t);                        // ce que fait control.c quand le départ ne part pas
    TEST_ASSERT_EQUAL(WF_SUSPENDED, w.state);
    wf_on_console(&w, SEV_CONSOLE_START, 100, t);
    TEST_ASSERT_EQUAL(WF_RUNNING, w.state);
    m = msg(WS_TIMER_ON, true, 1, WS_T_SPEED, 600, 600, 600);
    wf_on_msg(&w, &m, 0, t, &o);
    uint32_t warned = 0, sent = 0, t0 = t;
    run_hr(8000, 0, &m, &warned, &sent);
    TEST_ASSERT_TRUE(warned >= 4900);
    TEST_ASSERT_TRUE(sent - t0 >= 5000);
}

// Limite 6 km/h : la régulation ne prend pas d'avance au-dessus ; FC trop haute, la bande ralentit vite.
static void test_hr_limit_no_windup(void)
{
    setup(false);
    safety_set_user_limit(&s, 600);
    ws_msg_t m = msg(WS_TIMER_OFF, true, 0, WS_T_HR, 130, 140, 0);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    run_hr(1500000, 115, &m, NULL, NULL);
    TEST_ASSERT_EQUAL_UINT16(600, w.current_cs);
    TEST_ASSERT_TRUE(w.capped);                    // toujours rien d'appris au-dessus de la limite
    run_hr(61000, 150, &m, NULL, NULL);
    TEST_ASSERT_TRUE(w.current_cs < 600);
}

// Course libre : une pause faite pendant une 1re coupure ne relance pas la bande après la 2e.
static void test_free_run_second_link_loss(void)
{
    setup(false);
    ws_msg_t m = msg(WS_TIMER_OFF, false, 0, WS_T_NONE, 0, 0, 0);
    wf_on_msg(&w, &m, 0, t, &o);
    wf_arm(&w, t);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    run_hr(6000, 0, &m, NULL, NULL);
    TEST_ASSERT_EQUAL(WF_FREE, w.state);
    wf_on_link_lost(&w, t);
    m.timer = WS_TIMER_STOPPED;
    wf_on_msg(&w, &m, 0, t, &o);
    m.timer = WS_TIMER_ON;
    wf_on_msg(&w, &m, 0, t, &o);
    run_hr(6000, 0, &m, NULL, NULL);
    TEST_ASSERT_EQUAL(WF_FREE, w.state);
    wf_on_link_lost(&w, t);
    run_hr(20000, 0, &m, NULL, NULL);
    TEST_ASSERT_EQUAL(WF_SUSPENDED, w.state);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_start_on_timer);
    RUN_TEST(test_timer_already_running_needs_restart);
    RUN_TEST(test_first_msg_timer_running_needs_restart);
    RUN_TEST(test_anticipation_counts_start_warning);
    RUN_TEST(test_pause_resume_end);
    RUN_TEST(test_no_tm_refuses_start);
    RUN_TEST(test_no_tm_during_countdown);
    RUN_TEST(test_no_tm_resume);
    RUN_TEST(test_no_tm_cleared);
    RUN_TEST(test_auto_rearm);
    RUN_TEST(test_step_changes_and_hr);
    RUN_TEST(test_console_suspends_and_lost);
    RUN_TEST(test_key_then_console_start);
    RUN_TEST(test_free_run);
    RUN_TEST(test_learned_start_and_record);
    RUN_TEST(test_no_learn_keeps_current);
    RUN_TEST(test_learn_switched_off);
    RUN_TEST(test_learned_hr_step_anticipated);
    RUN_TEST(test_speed_step_measured);
    RUN_TEST(test_learned_start_corrected);
    RUN_TEST(test_learned_first_step_keeps_hold);
    RUN_TEST(test_long_step_measured_early);
    RUN_TEST(test_shorter_step_measured_at_end);
    RUN_TEST(test_long_step_without_middle);
    RUN_TEST(test_long_step_window_edge);
    RUN_TEST(test_long_step_keeps_middle_after_pause);
    RUN_TEST(test_long_step_middle_forgotten);
    RUN_TEST(test_capped_not_learned);
    RUN_TEST(test_hr_max_not_learned);
    RUN_TEST(test_learned_rise_needs_hr);
    RUN_TEST(test_learned_first_step_needs_hr);
    RUN_TEST(test_pause_not_learned);
    RUN_TEST(test_target_changes_before_index);
    RUN_TEST(test_resume_keeps_rise_hold);
    RUN_TEST(test_learning_off_before_start);
    RUN_TEST(test_stale_or_foreign_not_learned);
    RUN_TEST(test_learned_hr_step_not_anticipated);
    RUN_TEST(test_no_rise_without_hr_when_limit_raised);
    RUN_TEST(test_lower_limit_applies_to_held_speed);
    RUN_TEST(test_announced_rise_cancelled_without_hr);
    RUN_TEST(test_hr_bounds_apply_to_running_step);
    RUN_TEST(test_hr_bounds_apply_to_presend);
    RUN_TEST(test_hr_max_applies_when_lost);
    RUN_TEST(test_warning_restarts_after_lost);
    RUN_TEST(test_steady_restarts_after_lost);
    RUN_TEST(test_change_watch_forgets_step);
    RUN_TEST(test_change_watch_unsent_rise);
    RUN_TEST(test_change_watch_between_start_and_speed);
    RUN_TEST(test_queued_hr_rise_needs_hr);
    RUN_TEST(test_change_watch_running_timer);
    RUN_TEST(test_aborted_start_then_console);
    RUN_TEST(test_hr_limit_no_windup);
    RUN_TEST(test_free_run_second_link_loss);
    RUN_TEST(test_capped_at_send);
    RUN_TEST(test_very_old_hr_is_stale);
    RUN_TEST(test_new_activity_same_step);
    RUN_TEST(test_new_activity_same_step_lost);
    RUN_TEST(test_step_time_runs_while_suspended);
    return UNITY_END();
}
