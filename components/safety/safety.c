#include "safety.h"
#include <string.h>

// Codes Fitness Machine Status (dupliqués pour ne pas dépendre de ftms).
#define ST_STOPPED_BY_USER 0x02
#define ST_STOPPED_BY_SAFETY 0x03
#define ST_STARTED_BY_USER 0x04
#define ST_TARGET_SPEED 0x05
#define ST_CONTROL_LOST 0xFF

static bool before(uint32_t now, uint32_t until) { return (int32_t)(until - now) >= 0; }

void safety_init(safety_t *s, uint16_t user_limit_cs)
{
    memset(s, 0, sizeof(*s));
    s->user_limit_cs = user_limit_cs ? user_limit_cs : SAFETY_DEFAULT_LIMIT_CS;
    s->suspended = true;
    s->reason = SUSP_BOOT;
}

void safety_set_range(safety_t *s, uint16_t min_cs, uint16_t max_cs, uint16_t step_cs)
{
    s->range_known = true;
    s->min_cs = min_cs;
    s->max_cs = max_cs;
    s->step_cs = step_cs ? step_cs : 10;
}

void safety_forget_range(safety_t *s) { s->range_known = false; }

void safety_set_user_limit(safety_t *s, uint16_t cs) { s->user_limit_cs = cs; }

uint16_t safety_effective_max(const safety_t *s)
{
    uint16_t m = s->user_limit_cs;
    if (s->range_known && s->max_cs < m) m = s->max_cs;
    return m;
}

uint16_t safety_clamp_speed(const safety_t *s, uint16_t req)
{
    if (req == 0) return 0;
    uint16_t max = safety_effective_max(s);
    uint16_t min = s->range_known ? s->min_cs : 100;
    uint16_t step = s->range_known ? s->step_cs : 10;
    uint16_t v = req;
    if (v > max) v = max;
    if (v < min) v = min;
    // arrondi au pas, vers le bas pour ne jamais dépasser max
    uint16_t base = min;
    uint16_t k = (uint16_t)((v - base + step / 2) / step);
    uint16_t r = (uint16_t)(base + k * step);
    while (r > max && r >= base + step) r = (uint16_t)(r - step);
    return r;
}

static void expect_speed(safety_t *s, uint16_t cs, uint32_t now, uint32_t window)
{
    int slot = 0;
    for (int i = 0; i < 4; i++) {
        if (!s->speed_echo[i].used || !before(now, s->speed_echo[i].until)) { slot = i; break; }
        if ((int32_t)(s->speed_echo[i].until - s->speed_echo[slot].until) < 0) slot = i;
    }
    s->speed_echo[slot].cs = cs;
    s->speed_echo[slot].until = now + window;
    s->speed_echo[slot].used = true;
}

void safety_note_sent_speed(safety_t *s, uint16_t cs, uint32_t now) { expect_speed(s, cs, now, SAFETY_ECHO_MS); }

void safety_note_restart(safety_t *s, uint16_t cs, uint32_t now)
{
    if (cs) expect_speed(s, cs, now, SAFETY_RESTART_MS);
}

void safety_note_sent_start(safety_t *s, uint32_t now)
{
    s->start_echo_armed = true;
    s->start_echo_until = now + SAFETY_ECHO_MS;
}

void safety_note_sent_stop(safety_t *s, uint32_t now)
{
    s->stop_echo_armed = true;
    s->stop_echo_until = now + SAFETY_STOP_ECHO_MS;   // la bande s'arrête de toute façon
}

static bool consume_speed_echo(safety_t *s, int32_t v, uint32_t now)
{
    for (int i = 0; i < 4; i++) {
        if (!s->speed_echo[i].used || !before(now, s->speed_echo[i].until)) continue;
        int32_t d = v - (int32_t)s->speed_echo[i].cs;
        if (d < 0) d = -d;
        if (d <= SAFETY_ECHO_TOL_CS) {
            s->speed_echo[i].used = false;
            return true;
        }
    }
    return false;
}

safety_event_t safety_on_status(safety_t *s, uint8_t op, bool has_value, int32_t value, uint32_t now)
{
    switch (op) {
    case ST_TARGET_SPEED:
        if (has_value && consume_speed_echo(s, value, now)) return SEV_ECHO;
        safety_suspend(s, SUSP_CONSOLE_SPEED);
        return SEV_CONSOLE_SPEED;
    case ST_STOPPED_BY_USER:
        if (s->stop_echo_armed && before(now, s->stop_echo_until)) {
            s->stop_echo_armed = false;
            return SEV_ECHO;
        }
        safety_suspend(s, SUSP_CONSOLE_STOP);
        return (has_value && value == 2) ? SEV_CONSOLE_PAUSE : SEV_CONSOLE_STOP;
    case ST_STOPPED_BY_SAFETY:
        safety_suspend(s, SUSP_SAFETY_KEY);
        return SEV_SAFETY_KEY;
    case ST_STARTED_BY_USER:
        if (s->start_echo_armed && before(now, s->start_echo_until)) {
            s->start_echo_armed = false;
            return SEV_ECHO;
        }
        return SEV_CONSOLE_START;
    case ST_CONTROL_LOST:
        safety_suspend(s, SUSP_CONTROL_LOST);
        return SEV_CONTROL_LOST;
    default:
        return SEV_IGNORED;
    }
}

void safety_suspend(safety_t *s, safety_reason_t r)
{
    s->suspended = true;
    s->reason = r;
}

void safety_resume(safety_t *s)
{
    s->suspended = false;
    s->reason = SUSP_NONE;
}

const char *safety_reason_name(safety_reason_t r)
{
    switch (r) {
    case SUSP_NONE: return "aucune";
    case SUSP_BOOT: return "demarrage";
    case SUSP_USER_STOP: return "STOP";
    case SUSP_CONSOLE_SPEED: return "vitesse changee a la console";
    case SUSP_CONSOLE_STOP: return "arret a la console";
    case SUSP_SAFETY_KEY: return "cle de securite";
    case SUSP_CONTROL_LOST: return "controle perdu";
    case SUSP_LINK_LOST: return "liaison tapis perdue";
    case SUSP_CMD_NOT_APPLIED: return "consigne non appliquee";
    default: return "?";
    }
}

void bs_on_stop(beltstop_t *b, uint16_t reported_cs)
{
    // Vitesse d'avant l'arrêt prise au premier arrêt seulement : un 2e Status pendant le même arrêt (clé remise,
    // Stop rappuyé) arrive après la décélération et ne doit pas la remplacer.
    if (!b->stopped) b->stop_cs = b->run_cs;
    b->stopped = true;
    b->zero = reported_cs == 0;
}

bool bs_on_speed(beltstop_t *b, uint16_t reported_cs)
{
    if (reported_cs == 0) {
        b->zero = true;
        return false;
    }
    bool restarted = b->stopped && b->zero;
    if (restarted) b->stopped = false;
    b->zero = false;
    b->run_cs = reported_cs;
    return restarted;
}

void cc_on_sent_speed(cmdcheck_t *c, uint16_t cs, uint32_t now)
{
    if (!c->on || c->cs != cs) c->retries = 0;
    c->on = true;
    c->cs = cs;
    c->sent_ms = now;
}

cc_action_t cc_check(cmdcheck_t *c, uint16_t reported_cs, bool fresh, uint32_t now)
{
    if (!c->on) return CC_NONE;
    int d = (int)reported_cs - (int)c->cs;
    if (fresh && d >= -CC_TOL_CS && d <= CC_TOL_CS) {
        c->on = false;
        return CC_APPLIED;
    }
    if (now - c->sent_ms < CC_DELAY_MS || !fresh) return CC_NONE;
    if (c->retries < CC_RETRIES) {
        c->retries++;
        c->sent_ms = now;   // pas de second renvoi avant que celui-ci soit parti
        return CC_RESEND;
    }
    c->on = false;
    return CC_FAIL;
}

void sc_ask(stopcheck_t *c, uint8_t kind, uint32_t now)
{
    c->on = true;
    c->kind = kind;
    c->tries = 0;
    c->asked_ms = c->last_ms = now;
}

void sc_on_sent(stopcheck_t *c, uint32_t now) { c->last_ms = now; }

void sc_hurry(stopcheck_t *c, uint32_t now) { c->last_ms = now - SC_DELAY_MS; }

bool sc_console(stopcheck_t *c, uint32_t now)
{
    if (c->on && (int32_t)(now - c->asked_ms) < SC_DELAY_MS) return false;
    c->on = false;
    return true;
}

sc_action_t sc_check(stopcheck_t *c, bool queued, uint32_t now)
{
    if (!c->on) return SC_NONE;
    // Différences signées : la demande peut venir d'une autre tâche, une milliseconde « après » now.
    if ((int32_t)(now - c->asked_ms) > SC_GIVE_UP_MS) {
        c->on = false;
        return SC_FAIL;
    }
    if (queued || (int32_t)(now - c->last_ms) < SC_DELAY_MS) return SC_NONE;
    if (c->tries >= SC_RETRIES) {
        c->on = false;
        return SC_FAIL;
    }
    c->tries++;
    c->last_ms = now;
    return SC_RESEND;
}
