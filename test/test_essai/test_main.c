// SPDX-License-Identifier: AGPL-3.0-or-later
// Moteur de l'assistant « Essai du matériel » (parcours Tapis et Montre) face à un tapis et une
// montre simulés.
// Règles de sécurité testées : specs/scenario-essai-materiel.md § 3.
#include <string.h>
#include <unity.h>
#include "essai.h"
#include "ftms.h"

void setUp(void) {}
void tearDown(void) {}

// ---------- tapis simulé ----------

typedef struct {
    // réglages du tapis
    uint8_t code_ctrl, code_start, code_speed, code_stop, code_incl;
    bool echo_speed, echo_incl;
    bool react_pause;           // la pause arrête la bande
    uint16_t limit_cs;
    bool incline_ok;
    // réglages de l'utilisateur simulé
    bool do_gestures;           // fait les gestes demandés (+, Stop, Start, clé, STOP de la page)
    bool answers;               // répond aux questions
    bool page_alive;            // la page donne signe de vie
    uint8_t yes;                // réponse aux questions oui/non
    // état
    bool ready, moving, link;
    uint16_t speed;
    int16_t incl;
    uint32_t reco_at;
    // contrôles de sécurité
    uint16_t max_speed;
    int16_t max_incl;
    uint32_t warn_run;          // durée de l'alerte en cours (ms)
    int starts, unwarned, stops;
    bool hr;
    // montre simulée
    bool fp_conn, fp_sub, w_hr, field, ident;
    bool fp_on_ask, hr_on_ask;  // la montre se connecte / diffuse la FC quand on le demande
    uint32_t fp_dist_dm, steps;
    uint16_t fp_speed;
} sim_t;

static essai_t e;
static safety_t sf;
static sim_t S;
static uint32_t t;
static es_out_t o;

static void sim_default(void)
{
    memset(&S, 0, sizeof S);
    S.code_ctrl = S.code_start = S.code_speed = S.code_stop = S.code_incl = FTMS_RES_SUCCESS;
    S.echo_speed = S.echo_incl = true;
    S.react_pause = true;
    S.limit_cs = 600;
    S.incline_ok = true;
    S.do_gestures = S.answers = S.page_alive = true;
    S.yes = ES_A_YES;
    S.ready = S.link = true;
    safety_init(&sf, 600);
    safety_set_range(&sf, 100, 1800, 10);
    es_init(&e);
    t = 1000;
}

static es_in_t inputs(void)
{
    es_in_t in;
    memset(&in, 0, sizeof in);
    in.tm_ready = S.ready;
    in.moving = S.moving && S.speed > 0;
    in.speed_cs = S.speed;
    in.limit_cs = S.limit_cs;
    in.range_known = true;
    in.vmin_cs = 100;
    in.vmax_cs = 1800;
    in.vstep_cs = 10;
    in.feat_known = true;
    in.feat_machine = 0x0000140Cu;
    in.feat_target = S.incline_ok ? 0x00000003u : 0x00000001u;
    in.irange_known = S.incline_ok;
    in.imin_dp = 0;
    in.imax_dp = 150;
    in.istep_dp = 5;
    in.incline_ok = S.incline_ok;
    in.fp_conn = S.fp_conn;
    in.fp_sub = S.fp_sub;
    in.w_hr = S.w_hr;
    in.w_hr_bpm = S.w_hr ? 88 : 0;
    in.fp_dist_dm = S.fp_dist_dm / 360u;
    in.fp_speed_cs = S.fp_speed;
    in.steps = S.steps;
    in.w_ident = S.ident;
    return in;
}

static void status(uint8_t op, bool hv, int32_t v)
{
    safety_event_t ev = safety_on_status(&sf, op, hv, v, t);
    es_on_status(&e, ev, op, hv, v, t);
}

// Applique les commandes comme la carte principale (safety, Control Point, Status).
static void apply(const es_out_t *x)
{
    // Sécurité : départ ou hausse >= 0,5 km/h seulement après 5 s d'alerte.
    bool raise = x->cmd_speed && x->speed_cs >= (S.moving ? S.speed : 0) + SAFETY_WARN_DELTA_CS;
    if ((x->cmd_start || raise) && S.warn_run < SAFETY_WARN_MS - 100) S.unwarned++;
    if (x->cmd_ctrl) es_on_cp(&e, FTMS_OP_REQUEST_CONTROL, S.code_ctrl, t);
    if (x->cmd_stop) {
        S.stops++;
        safety_note_sent_stop(&sf, t);
        if (S.code_stop == FTMS_RES_SUCCESS) {
            S.moving = false;
            S.speed = 0;
        }
        es_on_cp(&e, FTMS_OP_STOP_PAUSE, S.code_stop, t);
    }
    if (x->cmd_pause) {
        safety_note_sent_stop(&sf, t);
        if (S.react_pause) {
            S.moving = false;
            S.speed = 0;
        }
        es_on_cp(&e, FTMS_OP_STOP_PAUSE, FTMS_RES_SUCCESS, t);
    }
    if (x->cmd_start) {
        S.starts++;
        safety_note_sent_start(&sf, t);
        safety_resume(&sf);
        if (S.code_start == FTMS_RES_SUCCESS) {
            S.moving = true;
            if (!S.speed) S.speed = 100;
        }
        es_on_cp(&e, FTMS_OP_START, S.code_start, t);
    }
    if (x->cmd_speed) {
        if (x->speed_cs > S.max_speed) S.max_speed = x->speed_cs;
        safety_note_sent_speed(&sf, x->speed_cs, t);
        if (S.code_speed == FTMS_RES_SUCCESS && S.moving) S.speed = x->speed_cs;
        es_on_cp(&e, FTMS_OP_SET_SPEED, S.code_speed, t);
        if (S.echo_speed && S.code_speed == FTMS_RES_SUCCESS) status(FTMS_ST_TARGET_SPEED, true, x->speed_cs);
    }
    if (x->cmd_incline) {
        if (x->incline_dp > S.max_incl) S.max_incl = x->incline_dp;
        if (S.code_incl == FTMS_RES_SUCCESS) S.incl = x->incline_dp;
        es_on_cp(&e, FTMS_OP_SET_INCLINE, S.code_incl, t);
        if (S.echo_incl && S.code_incl == FTMS_RES_SUCCESS) status(FTMS_ST_TARGET_INCLINE, true, x->incline_dp);
    }
    if (x->cmd_disconnect) {
        S.link = S.ready = false;
        es_on_link(&e, false, t);
        S.reco_at = t + 4000;
    }
    S.warn_run = x->warning ? S.warn_run + 100 : 0;
}

// L'utilisateur simulé : gestes demandés et réponses (une action par seconde au plus).
static void user(void)
{
    if (t % 1000 || !S.page_alive) return;   // gestes et réponses passent par la page
    es_on_page(&e, t);
    es_kind_t k = es_prompt_kind(e.prompt);
    if (k == ES_K_GESTURE && S.do_gestures && t - e.user_ms >= 2000) {
        switch (e.prompt) {
        case ES_I_PLUS: status(FTMS_ST_TARGET_SPEED, true, S.speed + 10); S.speed += 10; break;
        case ES_I_CSTOP: S.moving = false; S.speed = 0; status(FTMS_ST_STOPPED_BY_USER, true, 1); break;
        case ES_I_CSTART: S.moving = true; S.speed = 100; status(FTMS_ST_STARTED_BY_USER, false, 0); break;
        case ES_I_KEY: S.moving = false; S.speed = 0; status(FTMS_ST_STOPPED_BY_SAFETY, false, 0); break;
        case ES_I_FOOTPOD: if (S.fp_on_ask) S.fp_conn = S.fp_sub = true; break;
        case ES_I_HRBCAST: if (S.hr_on_ask) S.w_hr = true; break;
        case ES_I_PAGESTOP:
            if (es_on_user_stop(&e, true, t)) {   // control_stop envoie l'arrêt
                safety_note_sent_stop(&sf, t);
                S.moving = false;
                S.speed = 0;
                es_on_cp(&e, FTMS_OP_STOP_PAUSE, S.code_stop, t);
            }
            break;
        default: break;
        }
    } else if (S.answers && t - e.user_ms >= 2000) {
        if (k == ES_K_YESNO) es_answer(&e, e.prompt, S.yes, "", t);
        else if (k == ES_K_VALUE) es_answer(&e, e.prompt, ES_A_EXACT, "", t);
        else if (k == ES_K_DONE) es_answer(&e, e.prompt, ES_A_YES, "", t);
    }
}

static void tick(void)
{
    t += 100;
    if (!S.link && S.reco_at && t >= S.reco_at) {
        S.link = true;
        S.reco_at = 0;
        es_on_link(&e, true, t);
    }
    if (S.link && !S.ready && t >= S.reco_at + 1000) S.ready = true;   // abonnements refaits
    // Footpod : estimation de la bande (rampe 0,45 km/h/s vers 0 à l'arrêt), distance intégrée.
    uint16_t belt = S.moving ? S.speed : 0;
    if (belt >= S.fp_speed) S.fp_speed = belt;
    else S.fp_speed = S.fp_speed - belt > 4 ? (uint16_t)(S.fp_speed - 5) : belt;
    S.fp_dist_dm += S.fp_speed;   // en 1/360 dm (0,01 km/h pendant 0,1 s)
    if (S.field && t % 5000 == 0) S.steps++;
    user();
    es_in_t in = inputs();
    es_tick(&e, &in, t, &o);
    apply(&o);
    if (S.hr && S.moving) es_on_tm_hr(&e, 95);
}

static void run_until(uint32_t ms)
{
    uint32_t end = t + ms;
    while (t < end && e.state == ES_RUN) tick();
}

static void run_to_step(es_step_t s)
{
    for (uint32_t end = t + 300000; t < end && e.state == ES_RUN && e.step < s;) tick();
}

static uint8_t st(es_test_t x) { return e.res[x].st; }

static void start_c(uint8_t c)
{
    es_start(&e, t, c);
    TEST_ASSERT_EQUAL(ES_RUN, e.state);
}

static void start(void)
{
    es_start(&e, t, ES_C_TAPIS);
    TEST_ASSERT_EQUAL(ES_RUN, e.state);
}

// ---------- tests ----------

static void test_check_start(void)
{
    es_start_ctx_t c = {true, true, true, true, true, false, false, false, false};
    TEST_ASSERT_NULL(es_check_start(&c));
    c.apps_closed = false;
    TEST_ASSERT_EQUAL_STRING("liste de depart incomplete", es_check_start(&c));
    c.apps_closed = true;
    c.tm_ready = false;
    TEST_ASSERT_EQUAL_STRING("tapis non connecte", es_check_start(&c));
    c.tm_ready = true;
    c.moving = true;
    TEST_ASSERT_EQUAL_STRING("la bande tourne", es_check_start(&c));
    c.moving = false;
    c.session = true;
    TEST_ASSERT_NOT_NULL(es_check_start(&c));
    c.session = false;
    c.follow = true;
    TEST_ASSERT_NOT_NULL(es_check_start(&c));
    c.follow = false;
    c.ota = true;
    TEST_ASSERT_EQUAL_STRING("mise a jour en cours", es_check_start(&c));
}

static void test_full_run(void)
{
    sim_default();
    S.hr = true;
    start();
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_DONE, e.state);
    TEST_ASSERT_EQUAL(ES_END_COMPLET, e.end);
    for (int i = ES_NT_TAPIS; i < ES_NT; i++) TEST_ASSERT_EQUAL_MESSAGE(ES_ST_NONE, e.res[i].st, es_test_name((es_test_t)i));
    for (int i = 0; i < ES_NT_TAPIS; i++) TEST_ASSERT_NOT_EQUAL_MESSAGE(ES_ST_NONE, e.res[i].st, es_test_name((es_test_t)i));
    const es_test_t oks[] = {ES_T_SVC, ES_T_FEATURE, ES_T_RANGE, ES_T_SPEED, ES_T_HR, ES_T_CTRL, ES_T_START,
                             ES_T_SETSPD, ES_T_SETSPD_CONSOLE, ES_T_STOP, ES_T_STOP_PAGE, ES_T_PAUSE, ES_T_STUSER,
                             ES_T_STKEY, ES_T_STSTART, ES_T_STSPEED, ES_T_INCFEAT, ES_T_INCRANGE, ES_T_SETINC,
                             ES_T_STINCL, ES_T_RECO, ES_T_USB};
    for (size_t i = 0; i < sizeof oks / sizeof oks[0]; i++) TEST_ASSERT_EQUAL_MESSAGE(ES_ST_OK, st(oks[i]), es_test_name(oks[i]));
    TEST_ASSERT_EQUAL(ES_ST_NT, st(ES_T_STLOST));    // rien à provoquer : non testable
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_SETSPD_CONSOLE));
    TEST_ASSERT_EQUAL_INT16(400, e.res[ES_T_SETSPD_CONSOLE].att);
    // Sécurité : 4 km/h au plus, alerte de 5 s avant chaque départ et chaque hausse, bande arrêtée à la fin.
    TEST_ASSERT_EQUAL_UINT16(400, S.max_speed);
    TEST_ASSERT_EQUAL_INT(0, S.unwarned);
    TEST_ASSERT_TRUE(S.starts >= 4);
    TEST_ASSERT_FALSE(S.moving);
    TEST_ASSERT_TRUE(S.max_incl > 0 && S.max_incl <= ES_INCL_MAX_DP);
    TEST_ASSERT_EQUAL_INT16(0, S.incl);   // retour au minimum
    TEST_ASSERT_FALSE(es_active(&e));
}

static void test_speed_cap(void)
{
    sim_default();
    S.limit_cs = 300;   // limite utilisateur 3 km/h
    start();
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_DONE, e.state);
    TEST_ASSERT_EQUAL_UINT16(300, S.max_speed);
    TEST_ASSERT_EQUAL_UINT16(300, e.hi_cs);
    TEST_ASSERT_EQUAL_UINT16(150, e.lo_cs);
    TEST_ASSERT_EQUAL_INT(0, S.unwarned);
    sim_default();
    S.limit_cs = 2500;   // limite haute : le plafond de l'essai reste 4 km/h
    start();
    run_until(600000);
    TEST_ASSERT_EQUAL_UINT16(400, S.max_speed);
}

static void test_warning_before_raise(void)
{
    sim_default();
    start();
    run_to_step(ES_S_SPEED_UP);
    TEST_ASSERT_EQUAL(ES_S_SPEED_UP, e.step);
    TEST_ASSERT_TRUE(S.moving);
    uint32_t t_start = t;
    uint32_t first_speed = 0;
    while (e.state == ES_RUN && e.step == ES_S_SPEED_UP && !first_speed) {
        tick();
        if (o.cmd_speed) first_speed = t;
        if (t - t_start < 4900) TEST_ASSERT_FALSE(o.cmd_speed);
        if (!first_speed && t - t_start >= 200) TEST_ASSERT_TRUE(o.warning);
    }
    TEST_ASSERT_TRUE(first_speed - t_start >= SAFETY_WARN_MS);
    TEST_ASSERT_EQUAL_UINT16(400, o.speed_cs);
}

static void test_console_gesture_interrupts(void)
{
    sim_default();
    start();
    run_to_step(ES_S_SPEED_UP);
    run_until(1000);
    status(FTMS_ST_TARGET_SPEED, true, 550);   // « + » à la console pendant T4
    TEST_ASSERT_EQUAL(ES_DONE, e.state);
    TEST_ASSERT_EQUAL(ES_END_INTERROMPU, e.end);
    TEST_ASSERT_EQUAL(ES_R_GESTURE, e.reason);
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_CTRL));            // résultats déjà obtenus gardés
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_START));
    TEST_ASSERT_EQUAL(ES_ST_TBC, st(ES_T_STKEY));          // pas atteint
    TEST_ASSERT_EQUAL(ES_SRC_NONFAIT, e.res[ES_T_STKEY].src);
    TEST_ASSERT_EQUAL(ES_W_NOTRUN, e.res[ES_T_STKEY].why);
    // Plus aucune commande ensuite.
    for (int i = 0; i < 50; i++) {
        tick();
        TEST_ASSERT_FALSE(o.cmd_start || o.cmd_speed || o.cmd_stop);
    }
    // Clé retirée hors de T11, et Stop console hors de T8 : interruption aussi.
    sim_default();
    start();
    run_to_step(ES_S_PAUSE);
    status(FTMS_ST_STOPPED_BY_SAFETY, false, 0);
    TEST_ASSERT_EQUAL(ES_R_GESTURE, e.reason);
    sim_default();
    start();
    run_to_step(ES_S_SPEED_DOWN);
    t += 5000;   // hors de la fenêtre d'écho d'un arrêt
    status(FTMS_ST_STOPPED_BY_USER, true, 1);
    TEST_ASSERT_EQUAL(ES_R_GESTURE, e.reason);
    // Contrôle perdu : interruption, et stLost noté.
    sim_default();
    start();
    run_to_step(ES_S_START);
    status(FTMS_ST_CONTROL_LOST, false, 0);
    TEST_ASSERT_EQUAL(ES_R_CTRL_LOST, e.reason);
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_STLOST));
}

static void test_no_answer_stops_belt(void)
{
    sim_default();
    S.answers = false;   // l'utilisateur ne répond plus
    start();
    run_to_step(ES_S_START);
    while (e.state == ES_RUN && e.prompt != ES_Q_BELT_MOVES) tick();
    TEST_ASSERT_EQUAL(ES_Q_BELT_MOVES, e.prompt);
    TEST_ASSERT_TRUE(S.moving);
    uint32_t asked = t;
    int stops = S.stops;
    while (e.state == ES_RUN && t - asked < 70000) tick();
    TEST_ASSERT_EQUAL(ES_PAUSED, e.state);
    TEST_ASSERT_EQUAL(ES_R_NOANSWER, e.reason);
    TEST_ASSERT_TRUE(t - asked >= ES_NOANSWER_MS && t - asked <= ES_NOANSWER_MS + 200);
    TEST_ASSERT_EQUAL_INT(stops + 1, S.stops);
    TEST_ASSERT_FALSE(S.moving);
    // En pause : rien n'est renvoyé. « Continuer » reprend l'étape avec son alerte.
    for (int i = 0; i < 100; i++) {
        tick();
        TEST_ASSERT_FALSE(o.cmd_start || o.cmd_speed || o.cmd_stop);
    }
    S.answers = true;
    TEST_ASSERT_TRUE(es_resume(&e, t));
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_DONE, e.state);
    TEST_ASSERT_EQUAL(ES_END_COMPLET, e.end);
    TEST_ASSERT_EQUAL_INT(0, S.unwarned);
    // Bande arrêtée : une question peut attendre sans limite.
    sim_default();
    start();
    run_to_step(ES_S_USB);
    S.answers = false;
    run_until(200000);
    TEST_ASSERT_EQUAL(ES_RUN, e.state);
    TEST_ASSERT_EQUAL(ES_Q_USB, e.prompt);
}

static void test_page_lost_stops_belt(void)
{
    sim_default();
    start();
    run_to_step(ES_S_SPEED_DOWN);
    TEST_ASSERT_TRUE(S.moving);
    S.page_alive = false;
    uint32_t last = e.page_ms;
    while (e.state == ES_RUN) tick();
    TEST_ASSERT_EQUAL(ES_PAUSED, e.state);
    TEST_ASSERT_EQUAL(ES_R_PAGE, e.reason);
    TEST_ASSERT_TRUE(t - last >= ES_PAGE_MS && t - last <= ES_PAGE_MS + 200);
    TEST_ASSERT_FALSE(S.moving);
    // Bande arrêtée : la page peut se taire sans arrêt ni pause.
    sim_default();
    start();
    run_to_step(ES_S_USB);
    S.page_alive = false;
    S.answers = false;
    run_until(60000);
    TEST_ASSERT_EQUAL(ES_RUN, e.state);
}

static void test_refuse_while_active(void)
{
    sim_default();
    TEST_ASSERT_FALSE(es_active(&e));
    start();
    TEST_ASSERT_TRUE(es_active(&e));   // la carte principale refuse alors séance, suivi, mise à jour
    run_to_step(ES_S_SPEED_DOWN);
    S.page_alive = false;
    while (e.state == ES_RUN) tick();
    TEST_ASSERT_TRUE(es_active(&e));   // en pause aussi
    es_abort(&e, t);
    TEST_ASSERT_FALSE(es_active(&e));
    TEST_ASSERT_EQUAL(ES_END_INTERROMPU, e.end);
    TEST_ASSERT_EQUAL(ES_R_ABORT, e.reason);
}

static void test_gesture_timeout_question(void)
{
    sim_default();
    S.do_gestures = false;   // l'utilisateur ne fait pas le geste (ou le tapis ne le signale pas)
    start();
    run_to_step(ES_S_PLUS);
    while (e.state == ES_RUN && e.prompt != ES_I_PLUS) tick();
    uint32_t shown = t;
    while (e.state == ES_RUN && e.prompt == ES_I_PLUS) tick();
    TEST_ASSERT_EQUAL(ES_Q_PLUS, e.prompt);
    TEST_ASSERT_TRUE(t - shown >= ES_EVENT_MS && t - shown <= ES_EVENT_MS + 200);
    S.answers = false;
    tick();
    // « Oui, j'ai appuyé » sans rien capté : le tapis ne signale pas le geste (ko, même après un écho).
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_STSPEED));   // écho de nos consignes en T4
    TEST_ASSERT_TRUE(es_answer(&e, ES_Q_PLUS, ES_A_YES, "", t));
    tick();
    TEST_ASSERT_EQUAL(ES_ST_KO, st(ES_T_STSPEED));
    TEST_ASSERT_EQUAL(ES_W_NOGESTURE, e.res[ES_T_STSPEED].why);
    TEST_ASSERT_EQUAL(ES_S_CSTOP, e.step);
    // Geste capté : ok sans question.
    sim_default();
    start();
    run_to_step(ES_S_CSTART);
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_STUSER));
    TEST_ASSERT_EQUAL(ES_W_GESTURE, e.res[ES_T_STUSER].why);
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_STSPEED));
}

static void test_refused_command(void)
{
    sim_default();
    S.code_ctrl = FTMS_RES_NOT_PERMITTED;
    start();
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_DONE, e.state);
    TEST_ASSERT_EQUAL(ES_ST_KO, st(ES_T_CTRL));
    TEST_ASSERT_EQUAL_INT32(FTMS_RES_NOT_PERMITTED, e.res[ES_T_CTRL].v1);
    TEST_ASSERT_EQUAL(ES_ST_TBC, st(ES_T_START));
    TEST_ASSERT_EQUAL(ES_W_DEP, e.res[ES_T_START].why);
    TEST_ASSERT_EQUAL_INT32(ES_T_CTRL, e.res[ES_T_START].v1);
    TEST_ASSERT_EQUAL(ES_W_DEP, e.res[ES_T_SETSPD].why);
    TEST_ASSERT_EQUAL_INT(0, S.starts);   // aucune commande de mouvement
    TEST_ASSERT_EQUAL_UINT16(0, S.max_speed);
    // Consigne de vitesse refusée : T5 non testable, la suite continue.
    sim_default();
    S.code_speed = FTMS_RES_INVALID_PARAM;
    start();
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_ST_KO, st(ES_T_SETSPD));
    TEST_ASSERT_EQUAL(ES_W_DEP, e.res[ES_T_SETSPD_CONSOLE].why);
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_STOP));
    TEST_ASSERT_EQUAL(ES_END_COMPLET, e.end);
    // Inclinaison refusée : ko, écho non testable, retour au minimum et arrêt quand même.
    sim_default();
    S.code_incl = FTMS_RES_NOT_SUPPORTED;
    start();
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_ST_KO, st(ES_T_SETINC));
    TEST_ASSERT_EQUAL(ES_W_DEP, e.res[ES_T_STINCL].why);
    TEST_ASSERT_FALSE(S.moving);
}

static void test_page_stop(void)
{
    // STOP de la page hors de T14 : l'essai s'interrompt.
    sim_default();
    start();
    run_to_step(ES_S_SPEED_DOWN);
    TEST_ASSERT_FALSE(es_on_user_stop(&e, true, t));
    TEST_ASSERT_EQUAL(ES_R_STOP, e.reason);
    TEST_ASSERT_EQUAL(ES_END_INTERROMPU, e.end);
    // T14 : attendu, l'essai continue ; BOOT pendant T14 : interruption.
    sim_default();
    start();
    run_to_step(ES_S_PAGESTOP);
    while (e.state == ES_RUN && e.prompt != ES_I_PAGESTOP) tick();
    TEST_ASSERT_TRUE(S.moving);
    TEST_ASSERT_FALSE(es_on_user_stop(&e, false, t));
    TEST_ASSERT_EQUAL(ES_R_STOP, e.reason);
    sim_default();
    start();
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_STOP_PAGE));
}

static void test_link(void)
{
    // T12 : coupure voulue, reconnexion, rien de renvoyé.
    sim_default();
    start();
    run_to_step(ES_S_INCL);
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_RECO));
    TEST_ASSERT_EQUAL(ES_W_RECO, e.res[ES_T_RECO].why);
    TEST_ASSERT_TRUE(e.res[ES_T_RECO].v1 >= 4 && e.res[ES_T_RECO].v1 <= 7);
    // Perte de liaison ailleurs : interruption.
    sim_default();
    start();
    run_to_step(ES_S_SPEED_UP);
    es_on_link(&e, false, t);
    TEST_ASSERT_EQUAL(ES_R_LINK, e.reason);
    // Pas de reconnexion en 60 s : reco ko, essai interrompu.
    sim_default();
    start();
    run_to_step(ES_S_RECO);
    while (e.state == ES_RUN && e.step == ES_S_RECO && !S.reco_at) tick();
    S.reco_at = t + 120000;
    run_until(120000);
    TEST_ASSERT_EQUAL(ES_ST_KO, st(ES_T_RECO));
    TEST_ASSERT_EQUAL(ES_R_LINK, e.reason);
}

// T11 : bande en marche à la vitesse minimale, la clé retirée l'arrête. Le T900D n'envoie rien bande
// arrêtée (relevé du 2026-12-16) ; bande en marche, 0x03 ou un arrêt 0x02 comptent.
static void test_key_running(void)
{
    for (int variant = 0; variant < 2; variant++) {
        sim_default();
        S.do_gestures = false;
        start();
        run_to_step(ES_S_KEY);
        while (e.state == ES_RUN && e.prompt != ES_I_KEY) tick();
        TEST_ASSERT_TRUE(S.moving);
        TEST_ASSERT_EQUAL_UINT16(100, S.speed);   // vitesse minimale du tapis, pas 2 km/h
        S.moving = false;
        S.speed = 0;
        if (variant == 0) status(FTMS_ST_STOPPED_BY_SAFETY, false, 0);
        else status(FTMS_ST_STOPPED_BY_USER, true, 1);
        while (e.state == ES_RUN && e.step == ES_S_KEY && e.prompt != ES_Q_KEY_BACK) tick();
        TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_STKEY));
        TEST_ASSERT_EQUAL(ES_RUN, e.state);   // pas d'interruption
    }
}

// T13 : l'inclinaison part au moins 5 s après le départ de la bande (bande stabilisée).
static void test_incline_waits_settle(void)
{
    sim_default();
    start();
    run_to_step(ES_S_INCL);
    while (e.state == ES_RUN && !S.moving) tick();
    uint32_t t_moving = t;
    while (e.state == ES_RUN && e.step == ES_S_INCL && S.max_incl == 0) tick();
    TEST_ASSERT_TRUE(S.max_incl > 0);
    TEST_ASSERT_TRUE(t - t_moving >= ES_INCL_SETTLE_MS);
}

static void test_skip_and_answers(void)
{
    sim_default();
    start();
    run_to_step(ES_S_KEY);
    TEST_ASSERT_TRUE(es_skip(&e, t));
    TEST_ASSERT_EQUAL(ES_S_RECO, e.step);
    TEST_ASSERT_EQUAL(ES_W_SKIP, e.res[ES_T_STKEY].why);
    TEST_ASSERT_EQUAL(ES_SRC_NONFAIT, e.res[ES_T_STKEY].src);
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_END_PARTIEL, e.end);
    // Réponses : question en cours seulement, valeur lue obligatoire si « proche » ou « non ».
    sim_default();
    start();
    run_to_step(ES_S_SPEED_UP);
    S.answers = false;
    while (e.state == ES_RUN && e.prompt != ES_Q_CONSOLE_SPEED) tick();
    TEST_ASSERT_FALSE(es_answer(&e, ES_Q_BELT_MOVES, ES_A_YES, "", t));
    TEST_ASSERT_FALSE(es_answer(&e, ES_Q_CONSOLE_SPEED, ES_A_WRONG, "", t));
    TEST_ASSERT_FALSE(es_answer(&e, ES_Q_CONSOLE_SPEED, ES_A_WRONG, "abc", t));
    TEST_ASSERT_FALSE(es_answer(&e, ES_Q_CONSOLE_SPEED, 7, "4", t));
    TEST_ASSERT_TRUE(es_answer(&e, ES_Q_CONSOLE_SPEED, ES_A_WRONG, " 4,6 km/h", t));
    tick();
    TEST_ASSERT_EQUAL(ES_ST_KO, st(ES_T_SETSPD_CONSOLE));
    TEST_ASSERT_EQUAL_STRING("4.6", e.res[ES_T_SETSPD_CONSOLE].lu);
    TEST_ASSERT_EQUAL_INT16(400, e.res[ES_T_SETSPD_CONSOLE].att);
    // T12 commencé : pas de saut (on attend la reconnexion).
    sim_default();
    start();
    run_to_step(ES_S_RECO);
    while (e.state == ES_RUN && e.step == ES_S_RECO && !S.reco_at) tick();
    TEST_ASSERT_FALSE(es_skip(&e, t));
}

static void test_incline(void)
{
    // Pas d'inclinaison annoncée : T13 non testable, aucune consigne d'inclinaison.
    sim_default();
    S.incline_ok = false;
    start();
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_ST_KO, st(ES_T_INCFEAT));
    TEST_ASSERT_EQUAL(ES_ST_TBC, st(ES_T_SETINC));
    TEST_ASSERT_EQUAL(ES_W_DEP, e.res[ES_T_SETINC].why);
    TEST_ASSERT_EQUAL_INT16(0, S.max_incl);
    // Pas de 0,5 % : un pas au-dessus du minimum.
    sim_default();
    start();
    run_until(600000);
    TEST_ASSERT_EQUAL_INT16(5, S.max_incl);
    TEST_ASSERT_EQUAL_INT16(5, e.res[ES_T_SETINC].att);
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_STINCL));
    // Pas de l'écho : stIncl à confirmer.
    sim_default();
    S.echo_incl = false;
    start();
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_ST_TBC, st(ES_T_STINCL));
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_SETINC));
}

static void test_incline_cap(void)
{
    // Plage 3 à 15 %, pas de 3 % : jamais plus de 2 % → pas testable (un pas dépasse le plafond).
    es_in_t in;
    memset(&in, 0, sizeof in);
    essai_t x;
    es_init(&x);
    es_start(&x, 0, ES_C_TAPIS);
    in.tm_ready = true;
    in.irange_known = in.incline_ok = true;
    in.imin_dp = 0;
    in.imax_dp = 150;
    in.istep_dp = 30;
    es_out_t out;
    es_tick(&x, &in, 100, &out);
    TEST_ASSERT_EQUAL_INT16(ES_INCL_MAX_DP, x.incl_dp);
    es_init(&x);
    es_start(&x, 0, ES_C_TAPIS);
    in.imin_dp = 30;
    es_tick(&x, &in, 100, &out);
    TEST_ASSERT_EQUAL_INT16(30, x.incl_dp);   // minimum déjà au-dessus de 2 % : pas d'essai
}

static void test_names_and_id(void)
{
    TEST_ASSERT_EQUAL_STRING("setspd-console", es_test_name(ES_T_SETSPD_CONSOLE));
    TEST_ASSERT_EQUAL_STRING("stop-page", es_test_name(ES_T_STOP_PAGE));
    TEST_ASSERT_EQUAL_STRING("usb", es_test_name(ES_T_USB));
    uint8_t salt[16], addr[6] = {1, 2, 3, 4, 5, 6};
    for (int i = 0; i < 16; i++) salt[i] = (uint8_t)i;
    char id[19];
    es_machine_id(salt, addr, sizeof addr, 't', id);
    TEST_ASSERT_EQUAL_STRING("t-ce0132baa0354844", id);   // Python : hmac.new(bytes(range(16)), b'\1\2\3\4\5\6', sha256)
}

// ---------- parcours Montre (§ 4.2) ----------

static void watch_ok(void)
{
    S.fp_conn = S.fp_sub = S.w_hr = S.field = S.ident = true;
}

static void test_watch_full_run(void)
{
    sim_default();
    watch_ok();
    start_c(ES_C_MONTRE);
    run_until(900000);
    TEST_ASSERT_EQUAL(ES_DONE, e.state);
    TEST_ASSERT_EQUAL(ES_END_COMPLET, e.end);
    for (int i = 0; i < ES_NT_TAPIS; i++) TEST_ASSERT_EQUAL_MESSAGE(ES_ST_NONE, e.res[i].st, es_test_name((es_test_t)i));
    const es_test_t oks[] = {ES_T_FOOTPOD, ES_T_HRBCAST, ES_T_FIELD, ES_T_AUTOPAUSE, ES_T_ALLURE, ES_T_CADENCE,
                             ES_T_DISTANCE};
    for (size_t i = 0; i < sizeof oks / sizeof oks[0]; i++) TEST_ASSERT_EQUAL_MESSAGE(ES_ST_OK, st(oks[i]), es_test_name(oks[i]));
    TEST_ASSERT_EQUAL(ES_ST_NONE, st(ES_T_API));      // repris de la liste du SDK, pas mesuré
    TEST_ASSERT_EQUAL(ES_ST_NONE, st(ES_T_FOLLOW));   // M10 facultatif, pas fait par l'assistant
    TEST_ASSERT_TRUE(e.w_ident);
    // Valeurs attendues : 4 km/h = 15:00 /km, cadence 66 + 9,5 × 4 = 104, 2 min à 4 km/h ≈ 133 m.
    TEST_ASSERT_EQUAL_INT16(400, e.res[ES_T_ALLURE].att);
    TEST_ASSERT_EQUAL_INT16(104, e.res[ES_T_CADENCE].att);
    TEST_ASSERT_INT_WITHIN(15, 140, e.res[ES_T_DISTANCE].att);
    TEST_ASSERT_TRUE(e.res[ES_T_AUTOPAUSE].v1 > 0 && e.res[ES_T_AUTOPAUSE].v1 < 15000);   // footpod à 0
    // Sécurité : jamais plus de 4 km/h (≤ 5 km/h exigé), alerte de 5 s avant chaque départ et hausse.
    TEST_ASSERT_EQUAL_UINT16(400, S.max_speed);
    TEST_ASSERT_EQUAL_INT(0, S.unwarned);
    TEST_ASSERT_FALSE(S.moving);
}

static void test_both_courses(void)
{
    sim_default();
    S.hr = true;
    watch_ok();
    start_c(ES_C_TAPIS | ES_C_MONTRE);
    run_until(1500000);
    TEST_ASSERT_EQUAL(ES_END_COMPLET, e.end);
    for (int i = 0; i < ES_NT; i++) {
        if (i == ES_T_API || i == ES_T_FOLLOW) continue;
        TEST_ASSERT_NOT_EQUAL_MESSAGE(ES_ST_NONE, e.res[i].st, es_test_name((es_test_t)i));
    }
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_ALLURE));
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_SETSPD));
    TEST_ASSERT_EQUAL_UINT16(400, S.max_speed);
    TEST_ASSERT_EQUAL_INT(0, S.unwarned);
    TEST_ASSERT_FALSE(S.moving);
}

// Rien de la montre : footpod non relié en 30 s → les lectures (bande en marche) ne sont pas faites,
// la bande ne part jamais ; FC « activée » mais pas reçue → ko ; champ absent → à confirmer.
static void test_watch_missing(void)
{
    sim_default();
    start_c(ES_C_MONTRE);
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_END_COMPLET, e.end);
    TEST_ASSERT_EQUAL(ES_ST_KO, st(ES_T_FOOTPOD));
    TEST_ASSERT_EQUAL(ES_ST_KO, st(ES_T_HRBCAST));
    TEST_ASSERT_EQUAL(ES_W_NOWHR, e.res[ES_T_HRBCAST].why);
    TEST_ASSERT_EQUAL(ES_ST_TBC, st(ES_T_FIELD));
    const es_test_t deps[] = {ES_T_ALLURE, ES_T_CADENCE, ES_T_DISTANCE, ES_T_AUTOPAUSE};
    for (size_t i = 0; i < sizeof deps / sizeof deps[0]; i++) {
        TEST_ASSERT_EQUAL_MESSAGE(ES_ST_TBC, st(deps[i]), es_test_name(deps[i]));
        TEST_ASSERT_EQUAL(ES_W_DEP, e.res[deps[i]].why);
        TEST_ASSERT_EQUAL(ES_T_FOOTPOD, e.res[deps[i]].v1);
    }
    TEST_ASSERT_EQUAL_INT(0, S.starts);
    TEST_ASSERT_FALSE(e.w_ident);
}

// La montre se relie et diffuse la FC quand l'assistant le demande (A→Q, mesuré dans les 30 s).
static void test_watch_on_request(void)
{
    sim_default();
    S.field = true;
    S.fp_on_ask = S.hr_on_ask = true;
    start_c(ES_C_MONTRE);
    run_to_step(ES_S_W_PACE);
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_FOOTPOD));
    TEST_ASSERT_EQUAL(ES_SRC_MESURE, e.res[ES_T_FOOTPOD].src);
    TEST_ASSERT_EQUAL(ES_ST_OK, st(ES_T_HRBCAST));
    TEST_ASSERT_EQUAL(ES_SRC_MESURE, e.res[ES_T_HRBCAST].src);
}

// § 3.5 : geste à la console pendant le parcours Montre → interrompu.
static void test_watch_gesture_interrupts(void)
{
    sim_default();
    watch_ok();
    start_c(ES_C_MONTRE);
    run_to_step(ES_S_W_CADENCE);
    TEST_ASSERT_TRUE(S.moving);
    status(FTMS_ST_TARGET_SPEED, true, S.speed + 10);   // « + » à la console
    TEST_ASSERT_EQUAL(ES_DONE, e.state);
    TEST_ASSERT_EQUAL(ES_END_INTERROMPU, e.end);
    TEST_ASSERT_EQUAL(ES_R_GESTURE, e.reason);
}

// § 3.6 et 3.7 pendant le parcours Montre : question sans réponse 60 s, ou page muette 15 s
// pendant les 2 min de M6 (aucune question), bande en marche → arrêt et pause.
static void test_watch_no_answer_and_page_lost(void)
{
    sim_default();
    watch_ok();
    start_c(ES_C_MONTRE);
    run_to_step(ES_S_W_PACE);
    S.answers = false;
    run_until(120000);
    TEST_ASSERT_EQUAL(ES_PAUSED, e.state);
    TEST_ASSERT_EQUAL(ES_R_NOANSWER, e.reason);
    TEST_ASSERT_FALSE(S.moving);

    sim_default();
    watch_ok();
    start_c(ES_C_MONTRE);
    run_to_step(ES_S_W_DIST);
    run_until(3000);
    TEST_ASSERT_TRUE(S.moving);
    TEST_ASSERT_EQUAL(ES_P_AUTO, e.prompt);   // attente des 2 min, pas de question
    S.page_alive = false;
    run_until(30000);
    TEST_ASSERT_EQUAL(ES_PAUSED, e.state);
    TEST_ASSERT_EQUAL(ES_R_PAGE, e.reason);
    TEST_ASSERT_FALSE(S.moving);
    // « Continuer » : l'étape reprend avec une nouvelle alerte avant le départ.
    S.page_alive = true;
    TEST_ASSERT_TRUE(es_resume(&e, t));
    run_until(600000);
    TEST_ASSERT_EQUAL(ES_END_COMPLET, e.end);
    TEST_ASSERT_EQUAL_INT(0, S.unwarned);
    TEST_ASSERT_EQUAL_UINT16(400, S.max_speed);
}

// Limite utilisateur sous 4 km/h : la vitesse d'essai et les valeurs attendues suivent.
static void test_watch_low_limit(void)
{
    sim_default();
    watch_ok();
    S.limit_cs = 300;
    start_c(ES_C_MONTRE);
    run_until(900000);
    TEST_ASSERT_EQUAL(ES_END_COMPLET, e.end);
    TEST_ASSERT_EQUAL_UINT16(300, S.max_speed);
    TEST_ASSERT_EQUAL_INT16(300, e.res[ES_T_ALLURE].att);
    TEST_ASSERT_EQUAL_INT16(95, e.res[ES_T_CADENCE].att);   // 66 + 9,5 × 3 = 94,5
}

static void test_watch_names(void)
{
    TEST_ASSERT_EQUAL_STRING("footpod", es_test_name(ES_T_FOOTPOD));
    TEST_ASSERT_EQUAL_STRING("distance", es_test_name(ES_T_DISTANCE));
    TEST_ASSERT_EQUAL(ES_K_VALUE, es_prompt_kind(ES_Q_W_DIST));
    TEST_ASSERT_EQUAL(ES_K_YESNO, es_prompt_kind(ES_Q_AUTOPAUSE));
    TEST_ASSERT_EQUAL(ES_K_DONE, es_prompt_kind(ES_Q_W_READY));
    TEST_ASSERT_EQUAL(ES_K_GESTURE, es_prompt_kind(ES_I_HRBCAST));
    // Identifiant de montre : même calcul que le tapis, sur l'empreinte du champ (vecteur commun
    // avec test_sha256 : SHA-256(« tapis-uid-test »)[0..8]).
    uint8_t salt[16], h[8] = {0x34, 0x02, 0xcc, 0xec, 0x92, 0xf5, 0x03, 0x52};
    for (int i = 0; i < 16; i++) salt[i] = (uint8_t)i;
    char id[19];
    es_machine_id(salt, h, sizeof h, 'm', id);
    TEST_ASSERT_EQUAL_STRING("m-341631f4a0417ae3", id);
}

// Départ envoyé, bande pas encore partie (T900D : jusqu'à 9 s) : abandonner ou passer l'étape envoie l'arrêt.
static void start_then(bool skip)
{
    es_in_t in;
    memset(&in, 0, sizeof in);
    in.tm_ready = in.range_known = in.feat_known = in.fp_conn = in.fp_sub = in.w_hr = in.w_ident = true;
    in.w_hr_bpm = 88;
    in.limit_cs = 600;
    in.vmin_cs = 100;
    in.vmax_cs = 1800;
    in.vstep_cs = 10;
    es_init(&e);
    es_start(&e, 1000, ES_C_MONTRE);
    uint32_t x = 1000;
    bool started = false;
    for (; x < 400000 && !started; x += 100) {
        es_on_page(&e, x);
        if (x % 5000 == 0) in.steps++;
        es_tick(&e, &in, x, &o);
        if (o.cmd_ctrl) es_on_cp(&e, FTMS_OP_REQUEST_CONTROL, FTMS_RES_SUCCESS, x);
        es_kind_t k = es_prompt_kind(e.prompt);
        if (k == ES_K_YESNO || k == ES_K_DONE) es_answer(&e, e.prompt, ES_A_YES, "", x);
        started = o.cmd_start;
    }
    TEST_ASSERT_TRUE(started);
    if (skip) TEST_ASSERT_TRUE(es_skip(&e, x));
    else es_abort(&e, x);
    int stops = 0;
    for (uint32_t end = x + 3000; x < end; x += 100) {
        es_on_page(&e, x);
        es_tick(&e, &in, x, &o);
        stops += o.cmd_stop;
        TEST_ASSERT_FALSE(o.cmd_start);
    }
    TEST_ASSERT_EQUAL(1, stops);
}
static void test_abort_before_belt_moves(void) { start_then(false); }
static void test_skip_before_belt_moves(void) { start_then(true); }

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_check_start);
    RUN_TEST(test_full_run);
    RUN_TEST(test_speed_cap);
    RUN_TEST(test_warning_before_raise);
    RUN_TEST(test_console_gesture_interrupts);
    RUN_TEST(test_no_answer_stops_belt);
    RUN_TEST(test_page_lost_stops_belt);
    RUN_TEST(test_refuse_while_active);
    RUN_TEST(test_gesture_timeout_question);
    RUN_TEST(test_refused_command);
    RUN_TEST(test_page_stop);
    RUN_TEST(test_link);
    RUN_TEST(test_skip_and_answers);
    RUN_TEST(test_incline);
    RUN_TEST(test_incline_cap);
    RUN_TEST(test_names_and_id);
    RUN_TEST(test_watch_full_run);
    RUN_TEST(test_both_courses);
    RUN_TEST(test_watch_missing);
    RUN_TEST(test_watch_on_request);
    RUN_TEST(test_watch_gesture_interrupts);
    RUN_TEST(test_watch_no_answer_and_page_lost);
    RUN_TEST(test_watch_low_limit);
    RUN_TEST(test_watch_names);
    RUN_TEST(test_key_running);
    RUN_TEST(test_incline_waits_settle);
    RUN_TEST(test_abort_before_belt_moves);
    RUN_TEST(test_skip_before_belt_moves);
    return UNITY_END();
}
