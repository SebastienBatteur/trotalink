// SPDX-License-Identifier: AGPL-3.0-or-later
// Assistant « Essai du matériel », parcours Tapis et Montre. Voir essai.h et
// specs/scenario-essai-materiel.md (§ 3 Sécurité, § 4.1 Tapis, § 4.2 Montre).
#include "essai.h"
#include <stdio.h>
#include <string.h>
#include "ftms.h"
#include "sha256.h"

static const char *const TEST_NAMES[ES_NT] = {
    "svc", "feature", "range", "speed", "hr", "ctrl", "start", "setspd", "setspd-console", "stop", "stop-page",
    "pause", "stUser", "stKey", "stStart", "stSpeed", "stLost", "incFeat", "incRange", "setinc", "stIncl", "reco",
    "usb", "footpod", "hrbcast", "api", "field", "follow", "autopause", "allure", "cadence", "distance",
};

const char *es_test_name(es_test_t t) { return t < ES_NT ? TEST_NAMES[t] : "?"; }

// Tests de chaque étape (pour « passer » et « non testable »), terminés par ES_NT.
static const uint8_t STEP_TESTS[ES_NS][6] = {
    [ES_S_READ] = {ES_T_SVC, ES_T_FEATURE, ES_T_RANGE, ES_T_INCFEAT, ES_T_INCRANGE, ES_NT},
    [ES_S_CTRL] = {ES_T_CTRL, ES_NT},
    [ES_S_START] = {ES_T_START, ES_NT},
    [ES_S_SPEED_UP] = {ES_T_SETSPD, ES_T_STSPEED, ES_T_SPEED, ES_T_SETSPD_CONSOLE, ES_NT},
    [ES_S_SPEED_DOWN] = {ES_T_SETSPD, ES_T_SPEED, ES_T_SETSPD_CONSOLE, ES_NT},
    [ES_S_PAUSE] = {ES_T_PAUSE, ES_NT},
    [ES_S_PLUS] = {ES_T_STSPEED, ES_NT},
    [ES_S_CSTOP] = {ES_T_STUSER, ES_NT},
    [ES_S_CSTART] = {ES_T_STSTART, ES_NT},
    [ES_S_STOP] = {ES_T_STOP, ES_NT},
    [ES_S_KEY] = {ES_T_STKEY, ES_NT},
    [ES_S_RECO] = {ES_T_RECO, ES_NT},
    [ES_S_INCL] = {ES_T_SETINC, ES_T_STINCL, ES_NT},
    [ES_S_PAGESTOP] = {ES_T_STOP_PAGE, ES_NT},
    [ES_S_LOST] = {ES_T_STLOST, ES_NT},
    [ES_S_HR] = {ES_T_HR, ES_NT},
    [ES_S_USB] = {ES_T_USB, ES_NT},
    [ES_S_W_PREP] = {ES_NT},
    [ES_S_W_ID] = {ES_NT},
    [ES_S_W_FOOTPOD] = {ES_T_FOOTPOD, ES_NT},
    [ES_S_W_HR] = {ES_T_HRBCAST, ES_NT},
    [ES_S_W_PACE] = {ES_T_ALLURE, ES_NT},
    [ES_S_W_CADENCE] = {ES_T_CADENCE, ES_NT},
    [ES_S_W_DIST] = {ES_T_DISTANCE, ES_NT},
    [ES_S_W_AUTOPAUSE] = {ES_T_AUTOPAUSE, ES_NT},
    [ES_S_W_FIELD] = {ES_T_FIELD, ES_NT},
    [ES_S_END] = {ES_NT},
};

// État de la bande demandé avant le corps de l'étape.
typedef enum { NEED_NONE = 0, NEED_STOP, NEED_RUN } need_t;
static const uint8_t STEP_NEED[ES_NS] = {
    [ES_S_READ] = NEED_STOP, [ES_S_CTRL] = NEED_STOP, [ES_S_START] = NEED_STOP,
    [ES_S_SPEED_UP] = NEED_RUN, [ES_S_SPEED_DOWN] = NEED_RUN, [ES_S_PAUSE] = NEED_RUN, [ES_S_PLUS] = NEED_RUN,
    [ES_S_CSTOP] = NEED_RUN, [ES_S_CSTART] = NEED_STOP, [ES_S_STOP] = NEED_RUN, [ES_S_KEY] = NEED_RUN,
    [ES_S_RECO] = NEED_STOP, [ES_S_INCL] = NEED_STOP, [ES_S_PAGESTOP] = NEED_RUN, [ES_S_LOST] = NEED_NONE,
    [ES_S_HR] = NEED_NONE, [ES_S_USB] = NEED_STOP,
    [ES_S_W_PREP] = NEED_STOP, [ES_S_W_ID] = NEED_STOP, [ES_S_W_FOOTPOD] = NEED_STOP, [ES_S_W_HR] = NEED_STOP,
    [ES_S_W_PACE] = NEED_RUN, [ES_S_W_CADENCE] = NEED_RUN, [ES_S_W_DIST] = NEED_RUN, [ES_S_W_AUTOPAUSE] = NEED_RUN,
    [ES_S_W_FIELD] = NEED_STOP, [ES_S_END] = NEED_STOP,
};

#define BODY 10   // sous-étapes 0 à 9 : préparation de la bande ; 10 et plus : corps de l'étape

es_kind_t es_prompt_kind(es_prompt_t p)
{
    if (p >= ES_I_PLUS) return ES_K_GESTURE;
    if (p >= ES_Q_KEY_BACK) return ES_K_DONE;
    if (p >= ES_Q_CONSOLE_SPEED) return ES_K_VALUE;
    if (p >= ES_Q_BELT_MOVES) return ES_K_YESNO;
    return ES_K_NONE;
}

// ---------- résultats ----------

// Sévérité : ko l'emporte sur ok, ok sur tbc (une preuve vaut mieux qu'un doute).
static int rank(uint8_t st) { return st == ES_ST_KO ? 3 : st == ES_ST_OK ? 2 : st == ES_ST_TBC || st == ES_ST_NT ? 1 : 0; }

static void set_res(essai_t *e, es_test_t t, es_status_t st, es_source_t src, es_why_t why, int32_t v1, int32_t v2,
                    int16_t att, const char *lu)
{
    // Seulement les tests des parcours lancés (T1 et T2 servent aussi au parcours Montre seul).
    if (!(e->courses & (t < ES_NT_TAPIS ? ES_C_TAPIS : ES_C_MONTRE))) return;
    es_res_t *r = &e->res[t];
    if (rank(st) <= rank(r->st)) return;   // à égalité, le premier résultat reste
    r->st = (uint8_t)st;
    r->src = (uint8_t)src;
    r->why = (uint8_t)why;
    r->v1 = v1;
    r->v2 = v2;
    r->att = att;
    snprintf(r->lu, sizeof r->lu, "%s", lu ? lu : "");
    e->rev++;
}

static void res(essai_t *e, es_test_t t, es_status_t st, es_source_t src, es_why_t why, int32_t v1, int32_t v2)
{
    set_res(e, t, st, src, why, v1, v2, 0, NULL);
}

// Tests de l'étape pas encore notés.
static void mark_step(essai_t *e, es_step_t s, es_why_t why, int32_t v1)
{
    for (const uint8_t *t = STEP_TESTS[s]; *t != ES_NT; t++)
        if (e->res[*t].st == ES_ST_NONE) res(e, (es_test_t)*t, ES_ST_TBC, ES_SRC_NONFAIT, why, v1, 0);
}

// Réponse oui/non à « la bande a-t-elle réagi ? » après une commande acceptée.
static void res_confirm(essai_t *e, es_test_t t, uint8_t answer)
{
    es_status_t st = answer == ES_A_YES ? ES_ST_OK : answer == ES_A_NO ? ES_ST_KO : ES_ST_TBC;
    res(e, t, st, ES_SRC_USER, ES_W_RESP, e->resp_code, (int32_t)e->resp_ms);
}

// « Rien capté » : oui (le geste a été fait) = le tapis ne le signale pas.
static void res_nogesture(essai_t *e, es_test_t t, uint8_t answer)
{
    res(e, t, answer == ES_A_YES ? ES_ST_KO : ES_ST_TBC, ES_SRC_USER, ES_W_NOGESTURE, answer, 0);
}

// Lecture d'une valeur : exacte ou proche = ok, fausse = ko.
static void res_value(essai_t *e, es_test_t t, uint8_t answer, int16_t att, const char *lu)
{
    set_res(e, t, answer == ES_A_WRONG ? ES_ST_KO : ES_ST_OK, ES_SRC_USER, ES_W_USER, answer, 0, att, lu);
}

// ---------- déroulement ----------

static void go(essai_t *e, uint8_t sub, uint32_t now)
{
    e->sub = sub;
    e->t0 = now;
    e->prompt = ES_P_AUTO;
    e->answered = false;
    e->rev++;
}

static void ask(essai_t *e, es_prompt_t p, int16_t att, uint32_t now)
{
    e->prompt = p;
    e->att = att;
    e->answered = false;
    e->user_ms = now;
    e->rev++;
}

static void send(essai_t *e, uint8_t op, uint32_t now)
{
    e->wait_op = op;
    e->resp_got = e->resp_retry = false;
    e->resp_code = 0;
    e->cmd_ms = now;
}

// 1 : réponse reçue ; -1 : pas de réponse en 3 s ; 0 : on attend.
static int resp(const essai_t *e, uint32_t now)
{
    if (e->resp_got) return 1;
    return now - e->cmd_ms >= ES_CMD_MS ? -1 : 0;
}

static bool step_in_course(const essai_t *e, es_step_t s)
{
    if (s == ES_S_READ || s == ES_S_CTRL || s == ES_S_END) return true;
    return (e->courses & (s < ES_S_W_PREP ? ES_C_TAPIS : ES_C_MONTRE)) != 0;
}

static void next_step(essai_t *e, uint32_t now)
{
    do {
        if (e->step < ES_S_END) e->step = (es_step_t)(e->step + 1);
    } while (!step_in_course(e, e->step));
    e->wait_op = 0xFF;
    e->echo = e->gesture = e->page_stop = e->link_down = false;
    e->warn_on = false;
    go(e, 0, now);
}

static void finish(essai_t *e, es_end_t end)
{
    // Mesures de tout l'essai (T15, T16), même s'il s'arrête avant ces étapes.
    if (e->lost_seen) res(e, ES_T_STLOST, ES_ST_OK, ES_SRC_MESURE, ES_W_LOST, 0, 0);
    if (e->hr_seen) res(e, ES_T_HR, ES_ST_OK, ES_SRC_MESURE, ES_W_HR, e->hr_bpm, 0);
    for (int t = 0; t < ES_NT; t++)
        if (e->res[t].st == ES_ST_NONE && t != ES_T_API && t != ES_T_FOLLOW)   // jamais mesurés ici
            res(e, (es_test_t)t, ES_ST_TBC, ES_SRC_NONFAIT, ES_W_NOTRUN, 0, 0);
    e->state = ES_DONE;
    e->end = end;
    e->prompt = ES_P_NONE;
    e->warn_on = false;
    e->rev++;
}

static void interrupt(essai_t *e, es_reason_t r)
{
    if (e->state != ES_RUN && e->state != ES_PAUSED) return;
    e->reason = r;
    finish(e, ES_END_INTERROMPU);
}

static void pause_for(essai_t *e, es_reason_t r, es_out_t *out)
{
    e->state = ES_PAUSED;
    e->reason = r;
    e->prompt = ES_P_NONE;
    e->warn_on = false;
    out->cmd_stop = true;   // une fois : ensuite, plus rien n'est envoyé jusqu'à « Continuer »
    e->rev++;
}

// Alerte de 5 s ; true quand elle est finie (la commande peut partir).
static bool warn(essai_t *e, uint16_t cs, uint32_t now, es_out_t *out)
{
    if (!e->warn_on) {
        e->warn_on = true;
        e->warn_until = now + ES_WARN_MS;
        e->warn_cs = cs;
        e->prompt = ES_P_WARN;
        e->rev++;
    }
    if ((int32_t)(now - e->warn_until) >= 0) {
        e->warn_on = false;
        e->prompt = ES_P_AUTO;
        return true;
    }
    out->warning = true;
    out->warning_left_ms = e->warn_until - now;
    out->warning_cs = cs;
    return false;
}

static bool incline_testable(const essai_t *e) { return e->incl_dp > e->incl_min_dp; }

// Dépendances (§ 4.1 : commande refusée → étapes qui en dépendent non testables).
static bool deps_ok(const essai_t *e, es_test_t *dep)
{
    switch (e->step) {
    case ES_S_START:
        *dep = ES_T_CTRL;
        return e->ctrl_ok;
    case ES_S_SPEED_DOWN:
        if (e->ctrl_ok && e->start_ok && !e->spd_ok) {
            *dep = ES_T_SETSPD;
            return false;
        }
        // fallthrough
    case ES_S_SPEED_UP:
    case ES_S_PAUSE:
    case ES_S_PLUS:
    case ES_S_CSTOP:
    case ES_S_STOP:
    case ES_S_PAGESTOP:
    case ES_S_INCL:
        if (!e->ctrl_ok) {
            *dep = ES_T_CTRL;
            return false;
        }
        if (!e->start_ok) {
            *dep = ES_T_START;
            return false;
        }
        if (e->step == ES_S_INCL && !incline_testable(e)) {
            *dep = ES_T_INCFEAT;
            return false;
        }
        return true;
    case ES_S_W_PACE:
    case ES_S_W_CADENCE:
    case ES_S_W_DIST:
    case ES_S_W_AUTOPAUSE:
        // Montre : la bande doit tourner, le footpod doit être relié à la montre.
        if (!e->ctrl_ok) {
            *dep = ES_T_CTRL;
            return false;
        }
        if ((e->courses & ES_C_TAPIS) && !e->start_ok) {
            *dep = ES_T_START;
            return false;
        }
        if (e->res[ES_T_FOOTPOD].st != ES_ST_OK) {
            *dep = ES_T_FOOTPOD;
            return false;
        }
        return true;
    default:
        return true;
    }
}

// Préparation de la bande (arrêtée ou en marche à la vitesse de marche) ; true : corps de l'étape.
static bool prep(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out)
{
    if (e->sub >= BODY) return true;
    switch (e->sub) {
    case 0: {
        es_test_t dep = ES_T_CTRL;
        if (!deps_ok(e, &dep)) {
            mark_step(e, e->step, ES_W_DEP, dep);
            next_step(e, now);
            return false;
        }
        need_t n = (need_t)STEP_NEED[e->step];
        if (n == NEED_STOP && in->moving) {
            out->cmd_stop = true;
            go(e, 1, now);
            return false;
        }
        if (n == NEED_RUN && !in->moving) {
            go(e, 3, now);
            return false;
        }
        go(e, BODY, now);
        return true;
    }
    case 1:   // attend l'arrêt de la bande
        if (!in->moving) {
            go(e, BODY, now);
            return true;
        }
        if (now - e->t0 >= ES_STOPPED_MS) {
            out->cmd_stop = true;
            interrupt(e, ES_R_NOSTOP);
        }
        return false;
    case 3: {   // alerte, puis départ à la vitesse de marche (T11 : vitesse minimale du tapis)
        uint16_t cs = e->lo_cs;
        if (e->step == ES_S_KEY) {
            uint16_t mn = in->range_known && in->vmin_cs ? in->vmin_cs : 100;
            if (mn < cs) cs = mn;
        }
        if (warn(e, cs, now, out)) {
            out->cmd_start = out->cmd_speed = true;
            out->speed_cs = cs;
            go(e, 4, now);
        }
        return false;
    }
    case 4:
        if (in->moving) {
            go(e, BODY, now);
            return true;
        }
        if (now - e->t0 >= ES_MOVING_MS) {
            out->cmd_stop = true;
            interrupt(e, ES_R_NOSTART);
        }
        return false;
    default:
        go(e, 0, now);
        return false;
    }
}

// Arrondi vers le bas au pas du tapis, sans descendre sous son minimum.
static uint16_t to_step(const es_in_t *in, uint16_t cs)
{
    uint16_t st = in->range_known && in->vstep_cs ? in->vstep_cs : 10;
    cs = (uint16_t)(cs / st * st);
    if (in->range_known && cs < in->vmin_cs) cs = in->vmin_cs;
    return cs;
}

// Attente de fin de rampe : ~2 s puis 0,45 km/h par seconde (CLAUDE.md), plus 1 s de marge.
static uint32_t ramp_ms(uint16_t from, uint16_t to)
{
    uint32_t d = from > to ? (uint32_t)(from - to) : (uint32_t)(to - from);
    return 3000u + d * 1000u / 45u;
}

static void step_read(essai_t *e, const es_in_t *in, uint32_t now)
{
    e->info = *in;
    res(e, ES_T_SVC, ES_ST_OK, ES_SRC_MESURE, ES_W_READ, FTMS_UUID_SERVICE, 0);
    if (in->feat_known) res(e, ES_T_FEATURE, ES_ST_OK, ES_SRC_MESURE, ES_W_READ, (int32_t)in->feat_machine, (int32_t)in->feat_target);
    else res(e, ES_T_FEATURE, ES_ST_KO, ES_SRC_MESURE, ES_W_NOTREAD, 0, 0);
    if (in->range_known) res(e, ES_T_RANGE, ES_ST_OK, ES_SRC_MESURE, ES_W_READ, in->vmin_cs, in->vmax_cs);
    else res(e, ES_T_RANGE, ES_ST_KO, ES_SRC_MESURE, ES_W_NOTREAD, 0, 0);
    if (!in->feat_known) res(e, ES_T_INCFEAT, ES_ST_TBC, ES_SRC_MESURE, ES_W_NOTREAD, 0, 0);
    else if (in->feat_target & FTMS_TARGET_INCLINE) res(e, ES_T_INCFEAT, ES_ST_OK, ES_SRC_MESURE, ES_W_READ, (int32_t)in->feat_target, 0);
    else res(e, ES_T_INCFEAT, ES_ST_KO, ES_SRC_MESURE, ES_W_NOTANNOUNCED, (int32_t)in->feat_target, 0);
    if (in->irange_known) res(e, ES_T_INCRANGE, ES_ST_OK, ES_SRC_MESURE, ES_W_READ, in->imin_dp, in->imax_dp);
    else res(e, ES_T_INCRANGE, ES_ST_KO, ES_SRC_MESURE, ES_W_NOTREAD, 0, 0);

    // Vitesses d'essai : 4 km/h au plus, jamais au-dessus de la limite effective (§ 3.2).
    uint16_t cap = ES_CAP_CS;
    if (in->limit_cs && in->limit_cs < cap) cap = in->limit_cs;
    if (in->range_known && in->vmax_cs && in->vmax_cs < cap) cap = in->vmax_cs;
    e->hi_cs = to_step(in, cap);
    if (e->hi_cs > cap) e->hi_cs = cap;   // minimum du tapis au-dessus du plafond : on reste au plafond
    uint16_t lo = e->hi_cs >= 2 * ES_RUN_CS ? ES_RUN_CS : (uint16_t)(e->hi_cs / 2);
    e->lo_cs = to_step(in, lo);
    if (e->lo_cs > e->hi_cs) e->lo_cs = e->hi_cs;

    // Inclinaison d'essai : un pas au-dessus du minimum, au plus 2 % (§ 3.2).
    e->incl_min_dp = in->irange_known ? in->imin_dp : 0;
    if (e->incl_min_dp < 0) e->incl_min_dp = 0;   // pas de descente pendant l'essai
    e->incl_dp = e->incl_min_dp;
    if (in->incline_ok) {
        int16_t st = in->irange_known && in->istep_dp ? (int16_t)in->istep_dp : 10;
        int16_t t = (int16_t)(e->incl_min_dp + st);
        if (in->irange_known && t > in->imax_dp) t = in->imax_dp;
        if (t > ES_INCL_MAX_DP) t = ES_INCL_MAX_DP;
        if (t > e->incl_min_dp) e->incl_dp = t;
    }
    next_step(e, now);
}

// T4 / T5 : consigne de vitesse, écho, vitesse rapportée, lecture à la console.
static void step_speed(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out, bool up)
{
    uint16_t to = up ? e->hi_cs : e->lo_cs;
    switch (e->sub) {
    case BODY:
        // Hausse : alerte d'abord (toujours, même sous 0,5 km/h). Baisse : tout de suite.
        if (up && !warn(e, to, now, out)) return;
        e->from_cs = in->speed_cs;   // pour la durée de la rampe
        out->cmd_speed = true;
        out->speed_cs = to;
        send(e, FTMS_OP_SET_SPEED, now);
        e->echo = false;
        go(e, BODY + 1, now);
        return;
    case BODY + 1: {
        int r = resp(e, now);
        if (!r) return;
        if (r < 0 || e->resp_code != FTMS_RES_SUCCESS) {
            res(e, ES_T_SETSPD, ES_ST_KO, ES_SRC_MESURE, r < 0 ? ES_W_NORESP : ES_W_RESP, e->resp_code, (int32_t)e->resp_ms);
            e->spd_ok = false;
            mark_step(e, e->step, ES_W_DEP, ES_T_SETSPD);
            next_step(e, now);
            return;
        }
        res(e, ES_T_SETSPD, ES_ST_OK, ES_SRC_MESURE, ES_W_RESP, e->resp_code, (int32_t)e->resp_ms);
        e->spd_ok = true;
        e->sub = BODY + 2;   // t0 garde l'heure de l'envoi
        e->wait_ms = ramp_ms(e->from_cs, to);
        return;
    }
    case BODY + 2:
        if (now - e->t0 < e->wait_ms) return;
        if (in->speed_cs + 5 >= to && in->speed_cs <= to + 5)
            res(e, ES_T_SPEED, ES_ST_OK, ES_SRC_MESURE, ES_W_REACHED, in->speed_cs, to);
        else
            res(e, ES_T_SPEED, ES_ST_KO, ES_SRC_MESURE, ES_W_NOTREACHED, in->speed_cs, to);
        if (e->echo) res(e, ES_T_STSPEED, ES_ST_OK, ES_SRC_MESURE, ES_W_ECHO, e->echo_val, 0);
        else res(e, ES_T_STSPEED, ES_ST_TBC, ES_SRC_MESURE, ES_W_NOECHO, 0, 0);
        go(e, BODY + 3, now);
        ask(e, ES_Q_CONSOLE_SPEED, (int16_t)to, now);
        return;
    case BODY + 3:
        if (!e->answered) return;
        res_value(e, ES_T_SETSPD_CONSOLE, e->answer, (int16_t)to, e->lu);
        next_step(e, now);
        return;
    }
}

// Commande Stop/Pause/Start suivie de « la bande a-t-elle réagi ? ».
// Sous-étapes BODY.. BODY+3 ; retourne true quand la question a reçu sa réponse ou que la commande a échoué.
static bool cmd_confirm(essai_t *e, uint32_t now, es_out_t *out, es_test_t t, uint8_t op, es_prompt_t q,
                        bool *ok)
{
    switch (e->sub) {
    case BODY:
        if (op == FTMS_OP_STOP_PAUSE && t == ES_T_PAUSE) out->cmd_pause = true;
        else if (op == FTMS_OP_STOP_PAUSE) out->cmd_stop = true;
        else out->cmd_start = true;
        send(e, op, now);
        go(e, BODY + 1, now);
        return false;
    case BODY + 1: {
        int r = resp(e, now);
        if (!r) return false;
        if (r < 0 || e->resp_code != FTMS_RES_SUCCESS) {
            res(e, t, ES_ST_KO, ES_SRC_MESURE, r < 0 ? ES_W_NORESP : ES_W_RESP, e->resp_code, (int32_t)e->resp_ms);
            *ok = false;
            return true;
        }
        go(e, BODY + 2, now);
        return false;
    }
    case BODY + 2:   // la bande réagit en 1 à 2 s
        if (now - e->t0 < 2500) return false;
        go(e, BODY + 3, now);
        ask(e, q, 0, now);
        return false;
    case BODY + 3:
        if (!e->answered) return false;
        res_confirm(e, t, e->answer);
        *ok = e->answer != ES_A_NO;
        return true;
    default:
        return false;
    }
}

// Geste attendu à la console (A→Q) : consigne, puis question si rien n'est capté en 15 s.
// Retourne true quand l'étape est finie.
static bool gesture_step(essai_t *e, uint32_t now, es_test_t t, es_prompt_t ins, es_prompt_t q)
{
    switch (e->sub) {
    case BODY:
        e->gesture = false;
        go(e, BODY + 1, now);
        ask(e, ins, 0, now);
        return false;
    case BODY + 1:
        if (e->gesture) {
            res(e, t, ES_ST_OK, ES_SRC_MESURE, ES_W_GESTURE, e->gesture_op, (int32_t)(now - e->user_ms));
            return true;
        }
        if (now - e->user_ms >= ES_EVENT_MS) {
            go(e, BODY + 2, now);
            ask(e, q, 0, now);
        }
        return false;
    case BODY + 2:
        if (e->gesture) {   // capté pendant la question : la mesure l'emporte
            res(e, t, ES_ST_OK, ES_SRC_MESURE, ES_W_GESTURE, e->gesture_op, (int32_t)(now - e->user_ms));
            return true;
        }
        if (!e->answered) return false;
        res_nogesture(e, t, e->answer);
        return true;
    default:
        return false;
    }
}

static void step_key(essai_t *e, uint32_t now)
{
    if (e->sub < BODY + 10) {
        if (!gesture_step(e, now, ES_T_STKEY, ES_I_KEY, ES_Q_KEY)) return;
        // Clé retirée (captée ou confirmée) : il faut la remettre. Sinon, étape finie.
        if (e->res[ES_T_STKEY].st == ES_ST_OK || (e->sub == BODY + 2 && e->answer == ES_A_YES)) {
            go(e, BODY + 10, now);
            ask(e, ES_Q_KEY_BACK, 0, now);
        } else {
            next_step(e, now);
        }
        return;
    }
    if (e->answered) next_step(e, now);
}

static void step_reco(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out)
{
    switch (e->sub) {
    case BODY:
        out->cmd_disconnect = true;
        e->link_down = false;
        go(e, BODY + 1, now);
        return;
    case BODY + 1:
        if (e->link_down) {
            go(e, BODY + 2, now);
            return;
        }
        if (now - e->t0 >= ES_DISC_MS) {
            res(e, ES_T_RECO, ES_ST_TBC, ES_SRC_MESURE, ES_W_NORECO, 1, 0);
            next_step(e, now);
        }
        return;
    case BODY + 2:
        if (in->tm_ready) {
            // Rien n'est renvoyé à la reconnexion : la bande doit rester arrêtée.
            if (in->moving) res(e, ES_T_RECO, ES_ST_KO, ES_SRC_MESURE, ES_W_NOTREACHED, in->speed_cs, 0);
            else res(e, ES_T_RECO, ES_ST_OK, ES_SRC_MESURE, ES_W_RECO, (int32_t)((now - e->t0 + 500) / 1000), 0);
            next_step(e, now);
            return;
        }
        if (now - e->t0 >= ES_RECO_MS) {
            res(e, ES_T_RECO, ES_ST_KO, ES_SRC_MESURE, ES_W_NORECO, 0, 0);
            interrupt(e, ES_R_LINK);
        }
        return;
    }
}

static void step_incl(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out)
{
    switch (e->sub) {
    case BODY:   // départ à la vitesse de marche, avec alerte
        if (!warn(e, e->lo_cs, now, out)) return;
        out->cmd_start = out->cmd_speed = true;
        out->speed_cs = e->lo_cs;
        go(e, BODY + 1, now);
        return;
    case BODY + 1:
        if (in->moving) go(e, BODY + 2, now);
        else if (now - e->t0 >= ES_MOVING_MS) {
            out->cmd_stop = true;
            interrupt(e, ES_R_NOSTART);
        }
        return;
    case BODY + 2:   // la bande est partie : on la laisse atteindre sa vitesse avant d'incliner
        if (now - e->t0 < ES_INCL_SETTLE_MS) return;
        out->cmd_incline = true;
        out->incline_dp = e->incl_dp;
        send(e, FTMS_OP_SET_INCLINE, now);
        e->echo = false;
        go(e, BODY + 3, now);
        return;
    case BODY + 3: {
        int r = resp(e, now);
        if (!r) return;
        if (r < 0 || e->resp_code != FTMS_RES_SUCCESS) {
            res(e, ES_T_SETINC, ES_ST_KO, ES_SRC_MESURE, r < 0 ? ES_W_NORESP : ES_W_RESP, e->resp_code, (int32_t)e->resp_ms);
            res(e, ES_T_STINCL, ES_ST_TBC, ES_SRC_NONFAIT, ES_W_DEP, ES_T_SETINC, 0);
            go(e, BODY + 6, now);   // retour au minimum quand même, puis arrêt
            return;
        }
        e->sub = BODY + 4;   // t0 garde l'heure de l'envoi
        return;
    }
    case BODY + 4:   // plateau : quelques secondes pour monter d'un pas
        if (now - e->t0 < 6000) return;
        if (e->echo) res(e, ES_T_STINCL, ES_ST_OK, ES_SRC_MESURE, ES_W_ECHO, e->echo_val, 0);
        else res(e, ES_T_STINCL, ES_ST_TBC, ES_SRC_MESURE, ES_W_NOECHO, 0, 0);
        go(e, BODY + 5, now);
        ask(e, ES_Q_CONSOLE_INCL, e->incl_dp, now);
        return;
    case BODY + 5:
        if (!e->answered) return;
        res_value(e, ES_T_SETINC, e->answer, e->incl_dp, e->lu);
        go(e, BODY + 6, now);
        return;
    case BODY + 6:   // retour au minimum
        out->cmd_incline = true;
        out->incline_dp = e->incl_min_dp;
        send(e, FTMS_OP_SET_INCLINE, now);
        go(e, BODY + 7, now);
        return;
    case BODY + 7:
        if (now - e->t0 < 4000) return;
        out->cmd_stop = true;
        go(e, BODY + 8, now);
        return;
    case BODY + 8:
        if (!in->moving) next_step(e, now);
        else if (now - e->t0 >= ES_STOPPED_MS) {
            out->cmd_stop = true;
            interrupt(e, ES_R_NOSTOP);
        }
        return;
    }
}

static void step_pagestop(essai_t *e, uint32_t now)
{
    switch (e->sub) {
    case BODY:
        e->page_stop = false;
        go(e, BODY + 1, now);
        ask(e, ES_I_PAGESTOP, 0, now);
        return;
    case BODY + 1:   // le STOP de la page arrive par es_on_user_stop (qui attend la réponse)
        if (e->page_stop) go(e, BODY + 2, now);
        return;
    case BODY + 2: {
        int r = resp(e, now);
        if (!r) return;
        if (r < 0 || e->resp_code != FTMS_RES_SUCCESS) {
            res(e, ES_T_STOP_PAGE, ES_ST_KO, ES_SRC_MESURE, r < 0 ? ES_W_NORESP : ES_W_RESP, e->resp_code, (int32_t)e->resp_ms);
            next_step(e, now);
            return;
        }
        if (now - e->t0 >= 2500) {   // la bande réagit en 1 à 2 s
            go(e, BODY + 3, now);
            ask(e, ES_Q_BELT_STOPPED, 0, now);
        }
        return;
    }
    case BODY + 3:
        if (!e->answered) return;
        res_confirm(e, ES_T_STOP_PAGE, e->answer);
        next_step(e, now);
        return;
    }
}

static void step_usb(essai_t *e, uint32_t now)
{
    switch (e->sub) {
    case BODY:
        go(e, BODY + 1, now);
        ask(e, ES_Q_USB, 0, now);
        return;
    case BODY + 1:
        if (!e->answered) return;
        if (e->answer == ES_A_YES) {
            go(e, BODY + 2, now);
            ask(e, ES_Q_USB_LED, 0, now);
            return;
        }
        res(e, ES_T_USB, ES_ST_TBC, ES_SRC_USER, e->answer == ES_A_NO ? ES_W_NOUSB : ES_W_USER, e->answer, 0);
        next_step(e, now);
        return;
    case BODY + 2:
        if (!e->answered) return;
        res(e, ES_T_USB, e->answer == ES_A_YES ? ES_ST_OK : e->answer == ES_A_NO ? ES_ST_KO : ES_ST_TBC, ES_SRC_USER,
            ES_W_USER, e->answer, 0);
        next_step(e, now);
        return;
    }
}

// ---------- parcours Montre (§ 4.2) ----------

// Préparation : footpod appairé, activité Tapis de course démarrée, diffusion de la FC. La distance
// du footpod à cet instant sert de départ à M6 (l'activité commence ici, bande arrêtée).
static void step_w_prep(essai_t *e, const es_in_t *in, uint32_t now)
{
    if (e->sub == BODY) {
        go(e, BODY + 1, now);
        ask(e, ES_Q_W_READY, 0, now);
        return;
    }
    if (!e->answered) return;
    e->dist0_dm = in->fp_dist_dm;
    e->steps0 = in->steps;
    next_step(e, now);
}

// M1 : identification du champ (le relais la renvoie toutes les 10 s) ; sinon la page fait choisir
// le modèle. Pas de test noté.
static void step_w_id(essai_t *e, const es_in_t *in, uint32_t now)
{
    if (in->w_ident || now - e->t0 >= ES_W_FIELD_MS) {
        e->w_ident = in->w_ident;
        e->rev++;
        next_step(e, now);
    }
}

// M2 (footpod) et M3 (FC de la montre) : mesurés ; consigne si rien n'est là, 30 s d'attente.
static void step_w_footpod(essai_t *e, const es_in_t *in, uint32_t now)
{
    if (in->fp_conn) {
        res(e, ES_T_FOOTPOD, ES_ST_OK, ES_SRC_MESURE, ES_W_FP, in->fp_sub, 0);
        next_step(e, now);
        return;
    }
    if (e->sub == BODY) {
        go(e, BODY + 1, now);
        ask(e, ES_I_FOOTPOD, 0, now);
        return;
    }
    if (now - e->user_ms >= ES_W_WAIT_MS) {
        res(e, ES_T_FOOTPOD, ES_ST_KO, ES_SRC_MESURE, ES_W_NOFP, 0, 0);
        next_step(e, now);
    }
}

static void step_w_hr(essai_t *e, const es_in_t *in, uint32_t now)
{
    if (in->w_hr && e->sub <= BODY + 2) {
        res(e, ES_T_HRBCAST, ES_ST_OK, ES_SRC_MESURE, ES_W_WHR, in->w_hr_bpm, 0);
        next_step(e, now);
        return;
    }
    switch (e->sub) {
    case BODY:
        go(e, BODY + 1, now);
        ask(e, ES_I_HRBCAST, 0, now);
        return;
    case BODY + 1:
        if (now - e->user_ms >= ES_W_WAIT_MS) {
            go(e, BODY + 2, now);
            ask(e, ES_Q_HRBCAST, 0, now);
        }
        return;
    case BODY + 2:
        if (!e->answered) return;
        // Activée mais rien reçu : la montre ne la diffuse pas sur cette liaison.
        res(e, ES_T_HRBCAST, e->answer == ES_A_YES ? ES_ST_KO : ES_ST_TBC, ES_SRC_USER, ES_W_NOWHR, e->answer, 0);
        next_step(e, now);
        return;
    }
}

// Vitesse d'essai (4 km/h au plus) avant M4 à M6 : alerte, consigne, fin de rampe + 5 s de stabilité.
// Sous-étapes BODY à BODY+1 ; true quand la vitesse est tenue (corps de l'étape à partir de BODY+2).
static bool w_at_hi(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out)
{
    if (e->sub >= BODY + 2) return true;
    if (e->sub == BODY) {
        if (e->hi_ms && in->speed_cs + 5 >= e->hi_cs) {   // déjà à la vitesse d'essai
            go(e, BODY + 2, now);
            return true;
        }
        if (!warn(e, e->hi_cs, now, out)) return false;
        e->from_cs = in->speed_cs;
        out->cmd_speed = true;
        out->speed_cs = e->hi_cs;
        e->wait_ms = ramp_ms(e->from_cs, e->hi_cs) + 5000;
        go(e, BODY + 1, now);
        return false;
    }
    if (now - e->t0 < e->wait_ms) return false;
    e->hi_ms = now;
    go(e, BODY + 2, now);
    return true;
}

// M4 (allure), M5 (cadence), M6 (distance) : lectures sur la montre, avec la valeur attendue.
static void step_w_read(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out, es_test_t t, es_prompt_t q)
{
    if (!w_at_hi(e, in, now, out)) return;
    switch (e->sub) {
    case BODY + 2:
        if (q == ES_Q_W_DIST) {
            if (now - e->hi_ms < ES_W_DIST_MS) return;   // 2 min à la vitesse d'essai
            uint32_t d = in->fp_dist_dm > e->dist0_dm ? (in->fp_dist_dm - e->dist0_dm + 5) / 10 : 0;
            e->dist_m = d > 32767 ? 32767 : d;
            e->att = (int16_t)e->dist_m;
            go(e, BODY + 4, now);   // question quelques secondes plus tard : la montre a alors cette distance
            return;
        } else if (q == ES_Q_W_CADENCE) {
            e->att = (int16_t)(66 + (95 * (uint32_t)e->hi_cs + 500) / 1000);   // 66 + 9,5 × km/h
        } else {
            e->att = (int16_t)e->hi_cs;
        }
        go(e, BODY + 3, now);
        ask(e, q, e->att, now);
        return;
    case BODY + 3:
        if (!e->answered) return;
        res_value(e, t, e->answer, e->att, e->lu);
        next_step(e, now);
        return;
    case BODY + 4:   // M6 : distance relevée, question un peu après
        if (now - e->t0 < ES_W_DIST_SHOW_MS) return;
        go(e, BODY + 3, now);
        ask(e, q, e->att, now);
        return;
    }
}

// M7 : arrêt de la bande par le boîtier ; le footpod doit tomber à 0 et la montre se mettre en
// pause d'elle-même dans les 10 s.
static void step_w_autopause(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out)
{
    switch (e->sub) {
    case BODY:
        out->cmd_stop = true;
        go(e, BODY + 1, now);
        return;
    case BODY + 1:   // arrêt de la bande
        if (!in->moving) {
            go(e, BODY + 2, now);
            return;
        }
        if (now - e->t0 >= ES_STOPPED_MS) {
            out->cmd_stop = true;
            interrupt(e, ES_R_NOSTOP);
        }
        return;
    case BODY + 2:   // footpod à 0 (rampe de l'estimation), puis 10 s pour la pause automatique
        if (in->fp_speed_cs == 0 && !e->echo) {
            e->echo = true;
            e->echo_val = (int32_t)(now - e->t0);
        }
        if (now - e->t0 < (e->echo ? (uint32_t)e->echo_val + ES_W_PAUSE_MS : ES_STOPPED_MS)) return;
        go(e, BODY + 3, now);
        ask(e, ES_Q_AUTOPAUSE, 0, now);
        return;
    case BODY + 3:
        if (!e->answered) return;
        if (!e->echo)
            res(e, ES_T_AUTOPAUSE, ES_ST_KO, ES_SRC_MESURE, ES_W_NOFPZERO, in->fp_speed_cs, 0);
        else
            res(e, ES_T_AUTOPAUSE, e->answer == ES_A_YES ? ES_ST_OK : e->answer == ES_A_NO ? ES_ST_KO : ES_ST_TBC,
                ES_SRC_USER, ES_W_FPZERO, e->echo_val, e->answer);
        next_step(e, now);
        return;
    }
}

// M8 : messages du champ de données pendant l'essai (étapes vérifiées par le relais, CRC compris).
static void step_w_field(essai_t *e, const es_in_t *in, uint32_t now)
{
    uint32_t n = in->steps - e->steps0;
    if (n > 0 && (in->w_ident || now - e->t0 >= ES_W_FIELD_MS)) {
        res(e, ES_T_FIELD, ES_ST_OK, ES_SRC_MESURE, ES_W_FIELD, (int32_t)n, in->w_ident);
        next_step(e, now);
    } else if (now - e->t0 >= ES_W_FIELD_MS) {
        res(e, ES_T_FIELD, ES_ST_TBC, ES_SRC_MESURE, ES_W_NOFIELD, 0, in->w_ident);
        next_step(e, now);
    }
}

static void run_step(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out)
{
    if (!prep(e, in, now, out)) return;
    bool ok = true;
    switch (e->step) {
    case ES_S_READ:
        step_read(e, in, now);
        break;
    case ES_S_CTRL:
        if (e->sub == BODY) {
            out->cmd_ctrl = true;
            send(e, FTMS_OP_REQUEST_CONTROL, now);
            go(e, BODY + 1, now);
        } else {
            int r = resp(e, now);
            if (!r) break;
            e->ctrl_ok = r > 0 && e->resp_code == FTMS_RES_SUCCESS;
            res(e, ES_T_CTRL, e->ctrl_ok ? ES_ST_OK : ES_ST_KO, ES_SRC_MESURE, r < 0 ? ES_W_NORESP : ES_W_RESP,
                e->resp_code, (int32_t)e->resp_ms);
            next_step(e, now);
        }
        break;
    case ES_S_START:
        // Départ : alerte, Start/Resume, puis « la bande avance-t-elle ? » (≈ 1 km/h sur le T900D).
        if (e->sub == BODY && !warn(e, in->range_known ? in->vmin_cs : 100, now, out)) break;
        if (cmd_confirm(e, now, out, ES_T_START, FTMS_OP_START, ES_Q_BELT_MOVES, &ok)) {
            e->start_ok = ok;
            next_step(e, now);
        }
        break;
    case ES_S_SPEED_UP:
    case ES_S_SPEED_DOWN:
        step_speed(e, in, now, out, e->step == ES_S_SPEED_UP);
        break;
    case ES_S_PAUSE:
        if (e->sub < BODY + 10) {
            if (!cmd_confirm(e, now, out, ES_T_PAUSE, FTMS_OP_STOP_PAUSE, ES_Q_BELT_STOPPED, &ok)) break;
            go(e, BODY + 10, now);   // reprise
            break;
        }
        if (e->sub == BODY + 10) {
            if (in->moving) {   // la pause n'a pas arrêté la bande : rien à reprendre
                next_step(e, now);
                break;
            }
            if (!warn(e, e->lo_cs, now, out)) break;
            out->cmd_start = out->cmd_speed = true;
            out->speed_cs = e->lo_cs;
            go(e, BODY + 11, now);
        } else if (in->moving) {
            next_step(e, now);
        } else if (now - e->t0 >= ES_MOVING_MS) {
            out->cmd_stop = true;
            interrupt(e, ES_R_NOSTART);
        }
        break;
    case ES_S_PLUS:
        if (gesture_step(e, now, ES_T_STSPEED, ES_I_PLUS, ES_Q_PLUS)) next_step(e, now);
        break;
    case ES_S_CSTOP:
        if (gesture_step(e, now, ES_T_STUSER, ES_I_CSTOP, ES_Q_CSTOP)) next_step(e, now);
        break;
    case ES_S_CSTART:
        if (gesture_step(e, now, ES_T_STSTART, ES_I_CSTART, ES_Q_CSTART)) next_step(e, now);
        break;
    case ES_S_STOP:
        if (cmd_confirm(e, now, out, ES_T_STOP, FTMS_OP_STOP_PAUSE, ES_Q_BELT_STOPPED, &ok)) next_step(e, now);
        break;
    case ES_S_KEY:
        step_key(e, now);
        break;
    case ES_S_RECO:
        step_reco(e, in, now, out);
        break;
    case ES_S_INCL:
        step_incl(e, in, now, out);
        break;
    case ES_S_PAGESTOP:
        step_pagestop(e, now);
        break;
    case ES_S_LOST:
        if (e->lost_seen) res(e, ES_T_STLOST, ES_ST_OK, ES_SRC_MESURE, ES_W_LOST, 0, 0);
        else res(e, ES_T_STLOST, ES_ST_NT, ES_SRC_MESURE, ES_W_NOLOST, 0, 0);
        next_step(e, now);
        break;
    case ES_S_HR:
        if (e->hr_seen) res(e, ES_T_HR, ES_ST_OK, ES_SRC_MESURE, ES_W_HR, e->hr_bpm, 0);
        else res(e, ES_T_HR, ES_ST_TBC, ES_SRC_MESURE, ES_W_NOHR, 0, 0);
        next_step(e, now);
        break;
    case ES_S_USB:
        step_usb(e, now);
        break;
    case ES_S_W_PREP:
        step_w_prep(e, in, now);
        break;
    case ES_S_W_ID:
        step_w_id(e, in, now);
        break;
    case ES_S_W_FOOTPOD:
        step_w_footpod(e, in, now);
        break;
    case ES_S_W_HR:
        step_w_hr(e, in, now);
        break;
    case ES_S_W_PACE:
        step_w_read(e, in, now, out, ES_T_ALLURE, ES_Q_W_PACE);
        break;
    case ES_S_W_CADENCE:
        step_w_read(e, in, now, out, ES_T_CADENCE, ES_Q_W_CADENCE);
        break;
    case ES_S_W_DIST:
        step_w_read(e, in, now, out, ES_T_DISTANCE, ES_Q_W_DIST);
        break;
    case ES_S_W_AUTOPAUSE:
        step_w_autopause(e, in, now, out);
        break;
    case ES_S_W_FIELD:
        step_w_field(e, in, now);
        break;
    case ES_S_END:
    default:
        finish(e, e->skipped ? ES_END_PARTIEL : ES_END_COMPLET);
        break;
    }
}

// ---------- interface ----------

const char *es_check_start(const es_start_ctx_t *c)
{
    if (!c->key || !c->nobody || !c->stop_reach || !c->apps_closed) return "liste de depart incomplete";
    if (!c->tm_ready) return "tapis non connecte";
    if (c->moving) return "la bande tourne";
    if (c->session) return "une seance est en cours";
    if (c->follow) return "le suivi de la montre est en cours";
    if (c->ota) return "mise a jour en cours";
    return NULL;
}

void es_init(essai_t *e)
{
    memset(e, 0, sizeof *e);
    e->wait_op = 0xFF;
}

void es_start(essai_t *e, uint32_t now, uint8_t courses)
{
    uint16_t rev = e->rev;
    es_init(e);
    e->rev = (uint16_t)(rev + 1);
    e->courses = courses & (ES_C_TAPIS | ES_C_MONTRE);
    if (!e->courses) e->courses = ES_C_TAPIS;
    e->state = ES_RUN;
    e->step = ES_S_READ;
    e->page_ms = now;
    go(e, 0, now);
}

bool es_active(const essai_t *e) { return e->state == ES_RUN || e->state == ES_PAUSED; }

static void tick(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out)
{
    if (e->state != ES_RUN) return;
    // § 3.7 : page muette 15 s, bande en marche → arrêt.
    if (in->moving && now - e->page_ms >= ES_PAGE_MS) {
        pause_for(e, ES_R_PAGE, out);
        return;
    }
    // § 3.6 : consigne ou question sans réponse 60 s, bande en marche → arrêt.
    if (in->moving && es_prompt_kind(e->prompt) != ES_K_NONE && now - e->user_ms >= ES_NOANSWER_MS) {
        pause_for(e, ES_R_NOANSWER, out);
        return;
    }
    run_step(e, in, now, out);
}

void es_tick(essai_t *e, const es_in_t *in, uint32_t now, es_out_t *out)
{
    memset(out, 0, sizeof *out);
    e->moving = in->moving;
    if (in->moving) e->start_due = false;
    tick(e, in, now, out);
    // Départ envoyé mais bande pas encore partie (jusqu'à 9 s sur le T900D) : étape passée ou essai fini,
    // elle partirait toute seule. On l'arrête.
    if (e->start_due && (e->skip_stop || e->state == ES_DONE)) {
        out->cmd_stop = true;
        out->cmd_start = out->cmd_speed = false;
    }
    e->skip_stop = false;
    if (out->cmd_start) e->start_due = true;
    if (out->cmd_stop) e->start_due = false;
}

void es_on_page(essai_t *e, uint32_t now) { e->page_ms = now; }

void es_on_cp(essai_t *e, uint8_t op, uint8_t result, uint32_t now)
{
    if (e->state != ES_RUN || op != e->wait_op || e->resp_got) return;
    // « Contrôle non autorisé » : la carte redemande le contrôle et renvoie la commande une fois.
    if (result == FTMS_RES_NOT_PERMITTED && !e->resp_retry && op != FTMS_OP_REQUEST_CONTROL) {
        e->resp_retry = true;
        e->cmd_ms = now;
        return;
    }
    e->resp_got = true;
    e->resp_code = result;
    e->resp_ms = now - e->cmd_ms;
}

bool es_on_status(essai_t *e, safety_event_t ev, uint8_t op, bool has_value, int32_t value, uint32_t now)
{
    if (op == FTMS_ST_CONTROL_LOST) {
        e->lost_seen = true;
        e->rev++;
    }
    if (e->state == ES_PAUSED) {
        if (op == FTMS_ST_CONTROL_LOST) interrupt(e, ES_R_CTRL_LOST);
        return false;   // bande déjà arrêtée par la pause
    }
    if (e->state != ES_RUN) return false;
    bool body = e->sub >= BODY;
    // Échos de nos consignes (T4, T5 : vitesse ; T13 : inclinaison), dans les 3 s.
    if (op == FTMS_ST_TARGET_SPEED && ev == SEV_ECHO && body &&
        (e->step == ES_S_SPEED_UP || e->step == ES_S_SPEED_DOWN) && now - e->cmd_ms <= ES_ECHO_MS) {
        e->echo = true;
        e->echo_val = value;
        return true;
    }
    if (op == FTMS_ST_TARGET_INCLINE) {
        if (e->step == ES_S_INCL && body && has_value && value == e->incl_dp && now - e->cmd_ms <= ES_ECHO_MS) {
            e->echo = true;
            e->echo_val = value;
            return true;
        }
        return false;   // le parcours (course) traite les autres
    }
    // Geste demandé par l'étape (consigne affichée ou question « rien capté »).
    es_kind_t k = es_prompt_kind(e->prompt);
    bool waiting = k == ES_K_GESTURE || (k == ES_K_YESNO && e->sub == BODY + 2);
    if (waiting && !e->gesture) {
        bool hit = (e->step == ES_S_PLUS && ev == SEV_CONSOLE_SPEED) ||
                   (e->step == ES_S_CSTOP && (ev == SEV_CONSOLE_STOP || ev == SEV_CONSOLE_PAUSE)) ||
                   (e->step == ES_S_CSTART && ev == SEV_CONSOLE_START) ||
                   (e->step == ES_S_KEY && (ev == SEV_SAFETY_KEY || ev == SEV_CONSOLE_STOP || ev == SEV_CONSOLE_PAUSE));
        if (hit) {
            e->gesture = true;
            e->gesture_op = op;
            e->rev++;
            return true;
        }
    }
    switch (ev) {
    case SEV_CONTROL_LOST:
        interrupt(e, ES_R_CTRL_LOST);
        return false;
    case SEV_CONSOLE_SPEED:
        // T8 à T10 : la bande est menée par la console (vitesse après « + », départ console).
        // M7 : arrêt par le boîtier, comme T10.
        if (e->step == ES_S_CSTOP || e->step == ES_S_CSTART || e->step == ES_S_STOP || e->step == ES_S_KEY ||
            e->step == ES_S_W_AUTOPAUSE)
            return true;
        interrupt(e, ES_R_GESTURE);
        return false;
    case SEV_CONSOLE_STOP:
    case SEV_CONSOLE_PAUSE:
    case SEV_SAFETY_KEY:
        // T11 : la clé (retirée puis remise) peut aussi produire un arrêt.
        if (e->step == ES_S_KEY || (e->step == ES_S_CSTART && ev != SEV_SAFETY_KEY)) return true;
        interrupt(e, ES_R_GESTURE);
        return false;
    default:
        return false;   // écho, démarrage console (§ 3.5 : pas un motif d'interruption), ignoré
    }
}

void es_on_link(essai_t *e, bool up, uint32_t now)
{
    (void)now;
    if (up || !es_active(e)) return;
    if (e->state == ES_RUN && e->step == ES_S_RECO && e->sub == BODY + 1) {
        e->link_down = true;   // T12 : coupure voulue
        return;
    }
    interrupt(e, ES_R_LINK);
}

void es_on_tm_hr(essai_t *e, uint8_t bpm)
{
    if (!es_active(e) || !bpm) return;
    if (!e->hr_seen) e->rev++;
    e->hr_seen = true;
    e->hr_bpm = bpm;
}

bool es_on_user_stop(essai_t *e, bool from_page, uint32_t now)
{
    if (!es_active(e)) return false;
    if (e->state == ES_RUN && e->step == ES_S_PAGESTOP && e->sub == BODY + 1 && from_page) {
        e->page_stop = true;
        e->page_ms = now;
        send(e, FTMS_OP_STOP_PAUSE, now);   // l'arrêt part par control_stop : on attend sa réponse
        return true;
    }
    interrupt(e, ES_R_STOP);
    return false;
}

// Valeur lue : chiffres, séparateurs et unités courtes seulement (elle part dans le rapport public).
static size_t clean_lu(const char *in, char out[ES_LU_LEN])
{
    size_t k = 0;
    for (; in && *in && k + 1 < ES_LU_LEN; in++) {
        char c = *in;
        if ((c >= '0' && c <= '9') || c == '.' || c == ',' || c == ':' || c == '%' || c == '-' || c == ' ')
            out[k++] = c == ',' ? '.' : c;
    }
    while (k && out[k - 1] == ' ') k--;
    out[k] = 0;
    size_t s = 0;
    while (out[s] == ' ') s++;
    if (s) memmove(out, out + s, k - s + 1);
    return k - s;
}

bool es_answer(essai_t *e, es_prompt_t p, uint8_t code, const char *lu, uint32_t now)
{
    if (e->state != ES_RUN || p != e->prompt || e->answered) return false;
    es_kind_t k = es_prompt_kind(p);
    char v[ES_LU_LEN] = "";
    switch (k) {
    case ES_K_YESNO:
        if (code < ES_A_YES || code > ES_A_DUNNO) return false;
        break;
    case ES_K_VALUE:
        if (code < ES_A_EXACT || code > ES_A_WRONG) return false;
        if (code != ES_A_EXACT && !clean_lu(lu, v)) return false;   // « proche » ou « non » : valeur lue obligatoire
        break;
    case ES_K_DONE:
        if (code != ES_A_YES) return false;
        break;
    default:
        return false;   // consigne : on attend le geste, pas une réponse
    }
    e->answered = true;
    e->answer = code;
    memcpy(e->lu, v, sizeof v);
    e->page_ms = now;
    e->rev++;
    return true;
}

bool es_skip(essai_t *e, uint32_t now)
{
    if (e->state != ES_RUN || e->step >= ES_S_END) return false;
    // T12 : la coupure est partie, on attend la reconnexion (pas de saut au milieu).
    if (e->step == ES_S_RECO && e->sub > BODY) return false;
    e->skipped = true;
    e->skip_stop = true;
    e->page_ms = now;
    mark_step(e, e->step, ES_W_SKIP, 0);
    // T13 : inclinaison envoyée ou bande partie → retour au minimum puis arrêt quand même.
    if (e->step == ES_S_INCL && e->sub >= BODY + 1 && e->sub <= BODY + 5) {
        go(e, BODY + 6, now);
        return true;
    }
    next_step(e, now);
    return true;
}

bool es_resume(essai_t *e, uint32_t now)
{
    if (e->state != ES_PAUSED) return false;
    e->state = ES_RUN;
    e->reason = ES_R_NONE;
    e->page_ms = now;
    e->warn_on = false;
    e->wait_op = 0xFF;
    e->echo = e->gesture = e->page_stop = e->link_down = false;
    go(e, 0, now);   // l'étape reprend depuis le début (avec ses alertes)
    return true;
}

void es_abort(essai_t *e, uint32_t now)
{
    (void)now;
    interrupt(e, ES_R_ABORT);
}

uint32_t es_left_ms(const essai_t *e, uint32_t now)
{
    if (e->state != ES_RUN) return 0;
    if (e->warn_on) return (int32_t)(e->warn_until - now) > 0 ? e->warn_until - now : 0;
    es_kind_t k = es_prompt_kind(e->prompt);
    uint32_t lim = 0;
    if (e->prompt == ES_I_FOOTPOD || e->prompt == ES_I_HRBCAST) lim = ES_W_WAIT_MS;
    else if (k == ES_K_GESTURE && e->step != ES_S_PAGESTOP) lim = ES_EVENT_MS;
    else if (e->step == ES_S_W_DIST && e->sub == BODY + 2 && e->hi_ms)
        return now - e->hi_ms < ES_W_DIST_MS ? ES_W_DIST_MS - (now - e->hi_ms) : 0;
    else if (k != ES_K_NONE && e->moving) lim = ES_NOANSWER_MS;
    else if (e->step == ES_S_RECO && e->sub == BODY + 2) return now - e->t0 < ES_RECO_MS ? ES_RECO_MS - (now - e->t0) : 0;
    if (!lim) return 0;
    uint32_t el = now - e->user_ms;
    return el < lim ? lim - el : 0;
}

const char *es_state_name(es_state_t s)
{
    switch (s) {
    case ES_RUN: return "en cours";
    case ES_PAUSED: return "pause";
    case ES_DONE: return "fini";
    default: return "aucun";
    }
}

const char *es_end_name(es_end_t e)
{
    switch (e) {
    case ES_END_COMPLET: return "complet";
    case ES_END_PARTIEL: return "partiel";
    case ES_END_INTERROMPU: return "interrompu";
    default: return "";
    }
}

const char *es_reason_name(es_reason_t r)
{
    static const char *const N[] = {"", "pas de reponse", "page perdue", "geste a la console", "controle perdu",
                                    "liaison perdue", "STOP", "abandon", "la bande ne s'arrete pas",
                                    "la bande ne part pas"};
    return (unsigned)r < sizeof N / sizeof N[0] ? N[r] : "?";
}

const char *es_status_name(es_status_t s)
{
    return s == ES_ST_OK ? "ok" : s == ES_ST_KO ? "ko" : s == ES_ST_TBC ? "tbc" : s == ES_ST_NT ? "nt" : "";
}

const char *es_source_name(es_source_t s)
{
    return s == ES_SRC_MESURE ? "mesure" : s == ES_SRC_USER ? "utilisateur" : s == ES_SRC_NONFAIT ? "non-fait" : "";
}

void es_machine_id(const uint8_t salt[16], const uint8_t *data, size_t len, char prefix, char out[19])
{
    uint8_t h[32];
    tl_hmac_sha256(salt, 16, data, len, h);
    static const char HEX[] = "0123456789abcdef";
    out[0] = prefix;
    out[1] = '-';
    for (int i = 0; i < 8; i++) {
        out[2 + 2 * i] = HEX[h[i] >> 4];
        out[3 + 2 * i] = HEX[h[i] & 15];
    }
    out[18] = 0;
}
