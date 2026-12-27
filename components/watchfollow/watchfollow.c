#include "watchfollow.h"
#include <string.h>

void wf_init(watchfollow_t *w, const wf_settings_t *cfg)
{
    memset(w, 0, sizeof(*w));
    w->cfg = *cfg;
}

void wf_set_settings(watchfollow_t *w, const wf_settings_t *cfg)
{
    w->cfg = *cfg;
    if (!w->hr_step || !w->hr.active) return;
    // Étape FC en cours : nouvelles bornes tout de suite (baisse immédiate, hausse annoncée par le pacer).
    hrreg_set_bounds(&w->hr, cfg->hr_min_cs, cfg->hr_max_cs);
    if (w->lrn_wait) w->lrn_cs = w->hr.speed_cs;
}

void wf_arm(watchfollow_t *w, uint32_t now)
{
    w->last_tick_ms = now;   // le temps passé hors du suivi ne compte pas pour l'étape
    w->state = WF_ARMED;
    // Il faut voir le chrono arrêté avant qu'un départ compte : sans message (champ pas encore
    // connecté, code montre refusé) ou avec des messages perdus, on ne sait pas s'il tournait déjà.
    w->need_timer_off = !w->have_msg || w->lost || ws_timer_running(w->msg.timer);
    w->free_run = false;
    w->hold_cs = 0;
    w->current_cs = 0;
    w->no_tm = false;
}

void wf_disarm(watchfollow_t *w)
{
    hrreg_stop(&w->hr);
    w->state = WF_DISARMED;
    w->no_tm = false;
}

void wf_set_learn(watchfollow_t *w, const hrlearn_t *l)
{
    if (l) w->learn = *l;
    else hrl_clear(&w->learn);
    w->learn_dirty = false;
}

void wf_set_incline(watchfollow_t *w, int16_t incline_dp) { w->incline_dp = incline_dp; }

void wf_set_tm(watchfollow_t *w, bool ready) { w->tm_missing = !ready; }

// Chrono lancé sans tapis : rien ne part. Il faudra le voir arrêté puis relancé (tapis prêt) : un départ plus tard,
// seul, surprendrait l'utilisateur, peut-être loin de la bande.
static void refuse_no_tm(watchfollow_t *w)
{
    w->no_tm = true;
    w->need_timer_off = true;
}

static bool flat(const watchfollow_t *w) { return w->incline_dp >= -WF_FLAT_DP && w->incline_dp <= WF_FLAT_DP; }

static void record(watchfollow_t *w, uint8_t bpm, uint16_t cs)
{
    hrl_record(&w->learn, bpm, cs);
    w->learn_dirty = true;
    w->learned_bpm = bpm;
    w->learned_cs = cs;
}

static bool hr_fresh(const watchfollow_t *w, uint32_t now)
{
    // FC notée par une autre tâche, parfois juste « après » now ; pas plus, ou une FC vieille de 25 jours passerait.
    int32_t age = (int32_t)(now - w->last_hr_ms);
    return w->hr_seen && age >= -1000 && age <= HR_STALE_MS;
}

// Vitesse apprise pour une étape FC, dans les bornes de la régulation (comme hrreg_start) ; 0 sinon.
static uint16_t learned_start(const watchfollow_t *w, const ws_step_t *st)
{
    if (w->cfg.no_learn || st->type != WS_T_HR || st->lo == 0) return 0;
    uint16_t v = hrl_lookup(&w->learn, ws_hr_mid(st));
    if (v == 0) return 0;
    if (v > w->cfg.hr_max_cs) v = w->cfg.hr_max_cs;
    if (v < w->cfg.hr_min_cs) v = w->cfg.hr_min_cs;
    return v;
}

// Étape FC qui commence vraiment (pas une reprise) : durée et mesure du milieu à zéro.
static void clear_mid(watchfollow_t *w)
{
    w->hr_run_ms = 0;
    w->mid_bpm = w->mid_cs = 0;
    w->mid_n = 0;
}

// l : vitesse apprise pour cette FC (profil de la montre), qui remplace la vitesse du moment ; 0 : aucune,
// ou reprise (vitesse du moment).
static void start_hr(watchfollow_t *w, uint32_t now, uint16_t start_cs, uint16_t l)
{
    hrreg_params_t p;
    p.target_bpm = ws_hr_mid(&w->msg.cur);
    p.min_cs = w->cfg.hr_min_cs;
    p.max_cs = w->cfg.hr_max_cs;
    p.start_cs = l ? l : start_cs ? start_cs : w->cfg.open_cs;
    w->lrn_bpm = l ? p.target_bpm : 0;
    w->lrn_cs = l;
    p.rise_hold_ms = l ? HRL_RISE_MS : 0;
    p.gentle_ms = l ? HRL_GENTLE_MS : 0;
    w->capped = false;
    w->lrn_wait = l != 0;
    hrreg_start(&w->hr, &p, now);
}

// Reprise (chrono relancé, Start à la console) : régulation relancée, les mesures d'avant ne comptent plus. Une
// vitesse apprise pas encore atteinte reste à atteindre ; sinon l'attente avant une hausse garde ce qui en restait.
static void resume_hr(watchfollow_t *w, uint32_t now, uint16_t cs)
{
    uint32_t held = w->run_end_ms - w->hr.start_ms, hold = w->hr.p.rise_hold_ms, gentle = w->hr.p.gentle_ms;
    bool wait = w->lrn_wait;
    start_hr(w, now, cs, wait ? w->lrn_cs : 0);
    if (!wait && hold > held) w->hr.p.rise_hold_ms = hold - held;
    if (!wait && gentle > held) w->hr.p.gentle_ms = gentle - held;
}

void wf_forget_measures(watchfollow_t *w, uint32_t now)
{
    memset(&w->steady, 0, sizeof w->steady);
    clear_mid(w);
    if (!w->hr_step) return;
    if (w->lrn_wait) start_hr(w, now, w->current_cs, learned_start(w, &w->msg.cur));
    else start_hr(w, now, w->hr.speed_cs, 0);
}

void wf_set_sent(watchfollow_t *w, uint16_t cs)
{
    w->current_cs = w->hold_cs = cs;
    w->hr_sent_cs = 0;
    pacer_reset(&w->pacer, cs);
}

void wf_set_capped(watchfollow_t *w, uint16_t cs)
{
    if (w->state != WF_RUNNING || cs >= w->current_cs) return;
    w->current_cs = w->hold_cs = cs;
    w->pacer.last_sent_cs = cs;
}

uint16_t wf_check_switch(const watchfollow_t *w, uint16_t cs, uint16_t belt_cs, uint16_t min_cs)
{
    uint16_t top = belt_cs ? belt_cs : min_cs ? min_cs : 100;   // tapis qui annonce un minimum de 0 : 1 km/h
    return w->state == WF_RUNNING && cs > top ? top : cs;
}

uint16_t wf_check_hr(const watchfollow_t *w, uint16_t cs, uint32_t now)
{
    if (w->state != WF_RUNNING || !w->hr_sent_cs || cs <= w->hr_back_cs || hr_fresh(w, now)) return cs;
    return w->hr_back_cs;
}

// Consigne décidée : note si c'est une hausse permise par la FC du moment, et la vitesse à garder sans elle.
static void note_hr_rise(watchfollow_t *w, bool hr, uint16_t from, uint16_t to, uint32_t now)
{
    bool rise = hr && to > from && hr_fresh(w, now);
    w->hr_sent_cs = rise ? to : 0;
    w->hr_back_cs = rise ? from : 0;
}

void wf_change_watch(watchfollow_t *w)
{
    memset(&w->steady, 0, sizeof w->steady);
    memset(&w->msg, 0, sizeof w->msg);
    w->have_msg = false;
    w->lost = true;
    w->hr_seen = false;
    w->hr_sent_cs = 0;
    hrreg_stop(&w->hr);
    clear_mid(w);
    w->hr_step = false;
    w->lrn_bpm = 0;
    w->lrn_cs = 0;
    w->lrn_wait = false;
    w->retargeted = false;
    w->paused_seen = false;
    pacer_reset(&w->pacer, w->current_cs);
    if (w->state == WF_STARTING) w->state = WF_ARMED;
    if (w->state == WF_RESUMING) w->state = WF_PAUSED;
    if (w->state == WF_ARMED || w->state == WF_PAUSED) w->need_timer_off = true;
}

// Étape longue : une période de plus entre la 10e et la 20e minute de marche. Pas dans les 3 min qui suivent une
// reprise (la FC remonte), ni en côte, ni si la limite bloque la vitesse voulue.
static void note_mid(watchfollow_t *w, uint32_t now)
{
    uint8_t bpm;
    uint16_t cs;
    // La période qui vient de finir doit avoir commencé après la 10e minute.
    if (w->hr_run_ms < HRL_LONG_FROM_MS + HR_PERIOD_MS || w->hr_run_ms > HRL_LONG_TO_MS || w->capped || w->flat_ms < WF_FLAT_MS) return;
    if ((int32_t)(now - w->hr.start_ms) < HRL_RISE_MS || !hrreg_period(&w->hr, now, &bpm, &cs)) return;
    w->mid_bpm += bpm;
    w->mid_cs += cs;
    w->mid_n++;
}

// Étape de plus de 20 min : moyennes du milieu, si la FC y était proche de la cible.
static bool long_measure(const watchfollow_t *w, uint8_t *bpm, uint16_t *cs)
{
    if (!w->hr.active || w->hr_run_ms <= HRL_LONG_TO_MS || w->mid_n < HRL_LONG_MIN_N) return false;
    int avg = (int)((w->mid_bpm + w->mid_n / 2) / w->mid_n), err = avg - (int)w->hr.p.target_bpm;
    if (err < -HRL_LONG_ERR_BPM || err > HRL_LONG_ERR_BPM) return false;
    *bpm = (uint8_t)avg;
    *cs = (uint16_t)((w->mid_cs + w->mid_n / 2) / w->mid_n);
    return true;
}

// Fin d'une étape FC (ou de l'entraînement) : vitesse retenue si la FC était tenue (hrreg_learnable).
static void learn_end(watchfollow_t *w, uint32_t now)
{
    uint8_t bpm;
    uint16_t cs;
    if (w->state != WF_RUNNING) now = w->run_end_ms;   // pause, suspension : ce temps ne compte pas
    if (!w->hr_step || w->cfg.no_learn) return;
    if (long_measure(w, &bpm, &cs)) {   // mesurée avant la fatigue : la fin de l'étape ne compte pas
        record(w, bpm, cs);
        return;
    }
    if (w->flat_ms < WF_FLAT_MS || w->capped) return;
    if (hrreg_learnable(&w->hr, now, &bpm, &cs)) {
        record(w, bpm, cs);
    } else if (w->lrn_cs && hrreg_settled(&w->hr, now, &cs)) {
        // Partie d'une vitesse apprise : la droite est corrigée même si la FC n'a pas fini dans la cible.
        // Une vitesse de course reste une mesure de course (la marche a sa propre droite), et inversement.
        if (w->lrn_cs >= HRL_RUN_CS && cs < HRL_RUN_CS) cs = HRL_RUN_CS;
        if (w->lrn_cs < HRL_RUN_CS && cs >= HRL_RUN_CS) cs = HRL_RUN_CS - 1;
        record(w, w->hr.p.target_bpm, cs);
    }
}

static void new_step(watchfollow_t *w, float dist, uint32_t now)
{
    // Vitesse lue avant d'ajouter la mesure de l'étape finie : c'est elle que l'anticipation a envoyée.
    uint16_t l = learned_start(w, &w->msg.cur);
    learn_end(w, now);
    if (l == 0) l = learned_start(w, &w->msg.cur);
    w->step_id++;
    w->step_elapsed_ms = 0;
    clear_mid(w);
    w->step_dist_start_m = dist;
    w->hr_step = w->msg.workout_active && w->msg.cur.type == WS_T_HR && w->msg.cur.lo > 0;
    if (w->hr_step) {
        start_hr(w, now, w->current_cs, l);
    } else {
        hrreg_stop(&w->hr);
        w->lrn_bpm = 0;
        w->lrn_cs = 0;
        w->lrn_wait = false;
    }
}

static void finish(watchfollow_t *w, wf_out_t *out, bool stop_belt, uint32_t now)
{
    learn_end(w, now);
    if (stop_belt) out->cmd_stop = true;
    hrreg_stop(&w->hr);
    w->state = WF_DONE;
}

void wf_on_msg(watchfollow_t *w, const ws_msg_t *m, float dist, uint32_t now, wf_out_t *out)
{
    memset(out, 0, sizeof(*out));
    bool first = !w->have_msg;
    bool was_lost = w->lost;
    ws_msg_t prev = w->msg;
    w->msg = *m;
    w->have_msg = true;
    w->last_msg_ms = now;
    w->lost = false;
    w->msgs++;

    if (first || m->index != prev.index || m->workout_active != prev.workout_active ||
        m->cur.type != prev.cur.type || m->cur.lo != prev.cur.lo || m->cur.hi != prev.cur.hi) {
        // nouvelle étape (ou cible modifiée)
        // La montre change souvent la cible d'abord, l'index ensuite : l'étape finie est mesurée avec sa
        // propre cible dès le 1er changement, et le 2e ne recommence rien.
        bool same_workout = !first && m->workout_active == prev.workout_active;
        bool same_index = same_workout && m->index == prev.index;
        bool same_target = m->cur.type == prev.cur.type && m->cur.lo == prev.cur.lo && m->cur.hi == prev.cur.hi;
        bool late_index = same_workout && same_target && w->retargeted && now - w->retarget_ms <= WF_RETARGET_MS;
        if (!late_index) new_step(w, dist, now);
        w->retargeted = same_index;
        w->retarget_ms = now;
    }

    bool on = ws_timer_running(m->timer);
    bool off = m->timer == WS_TIMER_OFF;
    bool workout_ended = !first && prev.workout_active && !m->workout_active;

    // Chrono à zéro : activité neuve, même si elle commence par l'étape où la précédente s'est arrêtée (vu le
    // 2026-12-18 : le temps de l'ancienne comptait encore, hausse anticipée 90 s trop tôt). Étapes perdues avant le
    // départ : c'est peut-être une autre activité ; repartir de zéro fait partir la hausse plus tard, jamais trop tôt.
    if (off || (was_lost && w->state == WF_ARMED)) {
        w->step_elapsed_ms = 0;
        w->step_dist_start_m = dist;
    }

    switch (w->state) {
    case WF_ARMED:
        if (w->need_timer_off) {
            if (!on) w->need_timer_off = w->no_tm = false;
        } else if (on && w->tm_missing) {
            refuse_no_tm(w);
        } else if (on) {
            w->free_run = !m->workout_active;
            w->state = WF_STARTING;
            w->phase_start_ms = now;
        }
        break;
    case WF_STARTING:
        if (!on) w->state = WF_ARMED;       // bande pas encore partie : on attend à nouveau
        break;
    case WF_RESUMING:
        if (off) finish(w, out, true, now);
        else if (!on) w->state = WF_PAUSED;
        break;
    case WF_RUNNING:
    case WF_FREE:
        if (off || (workout_ended && w->state == WF_RUNNING)) {
            finish(w, out, true, now);
        } else if (!on) {
            out->cmd_pause = true;
            w->state = WF_PAUSED;
        }
        break;
    case WF_PAUSED:
        if (off) finish(w, out, true, now);
        else if (!on) w->need_timer_off = w->no_tm = false;
        else if (w->need_timer_off) {
            // vrai : autre montre, dont le chrono tournait déjà, ou reprise refusée faute de tapis
        } else if (w->tm_missing) {
            refuse_no_tm(w);
        } else {
            w->state = WF_RESUMING;
            w->phase_start_ms = now;
        }
        break;
    case WF_SUSPENDED:
        if (off) finish(w, out, false, now);
        else if (!on) {
            w->paused_seen = true;
            w->no_tm = false;
        } else if (w->paused_seen && w->tm_missing) {
            w->paused_seen = false;
            w->no_tm = true;
        } else if (w->paused_seen) {
            w->state = WF_RESUMING;
            w->phase_start_ms = now;
        }
        break;
    default:
        break;
    }

    if (w->state == WF_DONE && w->cfg.auto_rearm) {
        w->state = WF_ARMED;
        w->need_timer_off = on;
    }
}

void wf_on_console(watchfollow_t *w, safety_event_t ev, uint16_t belt_cs, uint32_t now)
{
    if (w->state == WF_FREE) return;   // course libre : la console a la main
    switch (ev) {
    case SEV_CONSOLE_SPEED:
    case SEV_CONSOLE_STOP:
    case SEV_CONSOLE_PAUSE:
    case SEV_SAFETY_KEY:
    case SEV_CONTROL_LOST:
        if (w->state == WF_STARTING || w->state == WF_RUNNING || w->state == WF_PAUSED ||
            w->state == WF_RESUMING) {
            w->state = WF_SUSPENDED;
            w->paused_seen = false;
            w->phase_start_ms = now;
        }
        break;
    case SEV_CONSOLE_START:
        // démarrage à la console = action explicite : on reprend le suivi depuis la vitesse
        // de la bande ; toute hausse sera annoncée par le pacer.
        if (w->state == WF_SUSPENDED && w->have_msg && ws_timer_running(w->msg.timer)) {
            if (w->hr_step) resume_hr(w, now, w->hr.speed_cs);
            w->state = w->free_run ? WF_FREE : WF_RUNNING;
            pacer_reset(&w->pacer, belt_cs);
            w->current_cs = belt_cs;
            w->no_tm = false;   // tapis là et bande relancée : le refus d'avant ne vaut plus
        }
        break;
    default:
        break;
    }
}

bool wf_resume_user(watchfollow_t *w, uint32_t now)
{
    if (w->state != WF_SUSPENDED) return true;
    if (w->tm_missing) {
        w->no_tm = true;
        return false;
    }
    w->need_timer_off = false;
    if (w->have_msg && ws_timer_running(w->msg.timer)) {
        w->state = WF_RESUMING;
        w->phase_start_ms = now;
    } else {
        w->state = WF_PAUSED;   // reprendra quand le chrono repartira
    }
    return true;
}

void wf_on_link_lost(watchfollow_t *w, uint32_t now)
{
    if (!wf_controls_belt(w)) return;
    w->state = WF_SUSPENDED;
    w->paused_seen = false;   // course libre comprise : une pause d'avant ne vaut pas pour cette coupure
    w->phase_start_ms = now;
}

void wf_on_hr(watchfollow_t *w, uint8_t bpm, uint32_t now)
{
    if (hrreg_valid_bpm(bpm)) {
        w->hr_seen = true;
        w->last_hr_ms = now;
    }
    if (w->state != WF_RUNNING) return;
    if (w->hr_step) hrreg_on_hr(&w->hr, bpm, now);
    else hrs_on_hr(&w->steady, bpm);
}

static uint16_t cur_desired(watchfollow_t *w, const safety_t *s, uint32_t now)
{
    uint16_t v = 0;
    if (w->msg.workout_active) {
        if (w->msg.cur.type == WS_T_SPEED && ws_speed_mid(&w->msg.cur) > 0) {
            v = safety_clamp_speed(s, ws_speed_mid(&w->msg.cur));
        } else if (w->hr_step && w->hr.active) {
            // Case « vitesse de départ apprise » décochée avant que la bande y soit : vitesse du moment.
            if (w->lrn_wait && w->cfg.no_learn) start_hr(w, now, w->current_cs, 0);
            hrreg_set_limit(&w->hr, safety_clamp_speed(s, safety_effective_max(s)));
            uint16_t want = hrreg_tick(&w->hr, now);
            v = safety_clamp_speed(s, want);
            if (want > safety_effective_max(s) || w->hr.limited) w->capped = true;
            if (w->state == WF_RUNNING) note_mid(w, now);
            if (w->lrn_wait && v == w->current_cs) {
                w->lrn_wait = false;
            } else if (w->lrn_wait && !hr_fresh(w, now)) {
                // Pas de FC : la bande ne va pas vers la vitesse apprise. Vitesse du moment (au départ :
                // « étape ouverte ») ; l'étape FC commence vraiment quand la FC revient.
                v = safety_clamp_speed(s, w->current_cs ? w->current_cs : w->cfg.open_cs);
                start_hr(w, now, 0, w->lrn_cs);
            }
            // Sans FC récente, jamais au-dessus de la dernière vitesse envoyée : la régulation peut viser plus haut
            // si la limite la bloquait et vient d'être relevée. Revérifié pendant les 5 s d'alerte (une vitesse
            // annoncée n'est pas envoyée). Y revenir (Start à la console) reste permis.
            uint16_t top = w->hold_cs > w->current_cs ? w->hold_cs : w->current_cs;
            if (w->state != WF_STARTING && !hr_fresh(w, now) && top && v > top) v = safety_clamp_speed(s, top);
        }
    }
    // Sans cible : vitesse gardée, sauf si la limite a été abaissée depuis ; au départ, « étape ouverte ».
    if (v == 0) v = safety_clamp_speed(s, w->hold_cs && w->state != WF_STARTING ? w->hold_cs : w->cfg.open_cs);
    return v;
}

// Vitesse à ne pas dépasser : limite du moment et, pour une étape FC en cours ou déjà anticipée, borne « FC max »
// (elle a pu être abaissée depuis), sans descendre sous la vitesse de l'étape en cours.
static uint16_t speed_top(const watchfollow_t *w, const safety_t *s)
{
    uint16_t max = safety_clamp_speed(s, safety_effective_max(s));
    if (w->pacer.presend_active ? !w->presend_hr : !w->hr_step) return max;
    uint16_t top = w->cfg.hr_max_cs < w->cfg.hr_min_cs ? w->cfg.hr_min_cs : w->cfg.hr_max_cs;
    if (!w->hr_step && top < w->presend_from_cs) top = w->presend_from_cs;
    top = safety_clamp_speed(s, top);
    return top < max ? top : max;
}

static void remaining(const watchfollow_t *w, float dist, uint16_t belt_cs, pacer_in_t *in)
{
    const ws_step_t *c = &w->msg.cur;
    if (c->dur_type == WS_D_TIME && c->dur > 0) {
        uint32_t tot = (uint32_t)c->dur * 1000u;
        in->remaining_known = true;
        in->step_total_ms = tot;
        in->remaining_ms = w->step_elapsed_ms >= tot ? 0 : tot - w->step_elapsed_ms;
    } else if (c->dur_type == WS_D_DISTANCE && c->dur > 0 && belt_cs >= 100) {
        float done = dist - w->step_dist_start_m;
        float left = (float)c->dur - done;
        if (left < 0) left = 0;
        in->remaining_known = true;
        in->remaining_ms = (uint32_t)(left * 360000.0f / belt_cs);
        in->step_total_ms = (uint32_t)((float)c->dur * 360000.0f / belt_cs);
    }
}

void wf_tick(watchfollow_t *w, const safety_t *s, float dist, uint16_t belt_cs, uint32_t now, wf_out_t *out)
{
    memset(out, 0, sizeof(*out));
    uint32_t dt = now - w->last_tick_ms;
    w->last_tick_ms = now;
    if (w->have_msg && (now - w->last_msg_ms) > WF_LOST_MS) w->lost = true;
    // Le chrono de l'étape tourne sur la montre dès son lancement, y compris pendant les 5 s
    // d'alerte avant le départ ou la reprise : sinon l'anticipation arrive 5 s trop tard
    // (vu sur le T900D le 2026-12-16 : hausse 4 s avant la fin de l'étape au lieu de 9).
    // Pareil bande arrêtée à la console ou par STOP : l'étape avance sur la montre tant que son chrono tourne.
    if (w->have_msg && ws_timer_running(w->msg.timer) && !w->lost) w->step_elapsed_ms += dt;
    if (w->state == WF_RUNNING) w->run_end_ms = now;
    if (w->state == WF_RUNNING && w->hr_step) w->hr_run_ms += dt;
    if (w->state == WF_RUNNING) w->flat_ms = !flat(w) ? 0 : w->flat_ms < WF_FLAT_MS ? w->flat_ms + dt : w->flat_ms;
    if (w->state != WF_STARTING && w->state != WF_RESUMING) w->start_warn_cs = 0;
    if (w->state != WF_RUNNING) hrs_tick(&w->steady, 0, now, NULL);   // le palier ne compte plus

    switch (w->state) {
    case WF_STARTING:
    case WF_RESUMING: {
        if (w->tm_missing) {
            // Tapis perdu pendant le décompte : rien ne part. Départ : de nouveau armé ; reprise : en pause. Dans les
            // deux cas, chrono à arrêter puis relancer.
            w->state = w->state == WF_STARTING ? WF_ARMED : WF_PAUSED;
            refuse_no_tm(w);
            return;
        }
        // Avant le départ : réglages, profil et mesures du moment (ils ont pu changer depuis la 1re étape reçue).
        if (w->state == WF_STARTING) clear_mid(w);
        if (w->state == WF_STARTING && w->hr_step) start_hr(w, now, 0, learned_start(w, &w->msg.cur));
        uint16_t target = w->free_run ? safety_clamp_speed(s, w->cfg.open_cs) : cur_desired(w, s, now);
        // Vitesse annoncée relevée pendant l'alerte (FC arrivée, étape changée) : 5 s complètes à nouveau.
        if (w->start_warn_cs && safety_requires_warning(w->start_warn_cs, target)) w->phase_start_ms = now;
        // (des relèvements successifs, petits chacun, s'ajoutent : la référence ne monte qu'avec une nouvelle alerte)
        if (!w->start_warn_cs || target < w->start_warn_cs || w->phase_start_ms == now) w->start_warn_cs = target;
        uint32_t el = now - w->phase_start_ms;
        if (el >= SAFETY_WARN_MS) {
            out->cmd_start = true;
            // course libre en reprise : la bande repart à la vitesse réglée à la console
            out->cmd_speed = !(w->free_run && w->state == WF_RESUMING);
            out->speed_cs = target;
            w->current_cs = w->hold_cs = target;
            // Départ vers une vitesse apprise : sans FC, ce serait « étape ouverte ». Reprise : vitesse d'avant.
            note_hr_rise(w, w->hr_step && w->state == WF_STARTING, safety_clamp_speed(s, w->cfg.open_cs), target, now);
            pacer_reset(&w->pacer, target);
            // Départ : la vitesse apprise de l'étape (lrn_cs) garde son attente avant hausse et sa correction en
            // fin d'étape. Reprise après une pause : vitesse du moment.
            if (w->hr_step && w->state == WF_STARTING) start_hr(w, now, target, w->lrn_cs);
            else if (w->hr_step) resume_hr(w, now, target);
            w->state = w->free_run ? WF_FREE : WF_RUNNING;
            w->no_tm = false;
        } else {
            out->warning = true;
            out->warning_left_ms = SAFETY_WARN_MS - el;
            out->warning_cs = target;
        }
        return;
    }
    case WF_RUNNING:
        break;
    default:
        return;
    }

    if (w->lost) {   // étapes perdues : vitesse gardée, sauf limite ou borne FC abaissée entre-temps
        uint16_t max = speed_top(w, s);
        if (w->current_cs > max) {
            out->cmd_speed = true;
            out->speed_cs = w->current_cs = w->hold_cs = max;
            w->hr_sent_cs = 0;
            w->pacer.last_sent_cs = max;
        }
        w->pacer.warn_active = false;                // une hausse annoncée avant la coupure le sera à nouveau
        hrs_tick(&w->steady, 0, now, NULL);          // palier plus surveillé : mesure à recommencer
        return;
    }

    pacer_in_t in;
    memset(&in, 0, sizeof in);
    in.step_id = w->step_id;
    in.desired_cs = cur_desired(w, s, now);
    in.max_cs = speed_top(w, s);
    if (w->msg.workout_active && w->msg.next_valid) {
        // Étape suivante à vitesse connue : cible d'allure, ou cible FC dont la vitesse est apprise (FC
        // reçue seulement ; revérifié à chaque tick, donc aussi pendant l'alerte).
        uint16_t next = w->msg.next.type == WS_T_SPEED ? ws_speed_mid(&w->msg.next)
                        : hr_fresh(w, now)               ? learned_start(w, &w->msg.next)
                                                         : 0;
        if (next > 0) {
            in.next_valid = true;
            in.next_cs = safety_clamp_speed(s, next);
            remaining(w, dist, belt_cs, &in);
        }
    }
    pacer_out_t po;
    pacer_tick(&w->pacer, &in, now, &po);
    if (po.send) {
        out->cmd_speed = true;
        out->speed_cs = po.send_cs;
        if (po.anticipated) {
            w->presend_hr = w->msg.next.type == WS_T_HR;
            w->presend_from_cs = w->current_cs;
        }
        note_hr_rise(w, po.anticipated ? w->msg.next.type == WS_T_HR : w->hr_step, w->current_cs, po.send_cs, now);
        w->current_cs = w->hold_cs = po.send_cs;
    }
    out->warning = po.warning;
    out->warning_left_ms = po.warning_left_ms;
    out->warning_cs = po.warning_cs;

    // Étape d'allure (ou sans cible) : vitesse constante et FC stabilisée, une mesure de plus pour la droite.
    int gap = (int)belt_cs - (int)w->current_cs;
    bool counts = !w->hr_step && !w->cfg.no_learn && flat(w) && w->current_cs >= HRL_RUN_CS && gap >= -10 && gap <= 10;
    uint8_t bpm;
    if (hrs_tick(&w->steady, counts ? w->current_cs : 0, now, &bpm)) record(w, bpm, w->current_cs);
}

bool wf_controls_belt(const watchfollow_t *w)
{
    return w->state == WF_STARTING || w->state == WF_RUNNING || w->state == WF_FREE ||
           w->state == WF_PAUSED || w->state == WF_RESUMING;
}

const char *wf_state_name(wf_state_t s)
{
    switch (s) {
    case WF_DISARMED: return "desarme";
    case WF_ARMED: return "arme";
    case WF_STARTING: return "depart";
    case WF_RUNNING: return "suit la montre";
    case WF_FREE: return "course libre";
    case WF_PAUSED: return "pause montre";
    case WF_RESUMING: return "reprise";
    case WF_SUSPENDED: return "suspendu";
    case WF_DONE: return "termine";
    default: return "?";
    }
}
