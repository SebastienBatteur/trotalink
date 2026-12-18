#include "pacer.h"
#include "safety.h"
#include <string.h>

void pacer_reset(pacer_t *p, uint16_t sent_cs)
{
    memset(p, 0, sizeof(*p));
    p->last_sent_cs = sent_cs;
}

uint32_t pacer_lead_ms(uint16_t from, uint16_t to, uint32_t step_total_ms)
{
    if (to <= from) return 0;
    uint32_t lead = PACER_LEAD_BASE_MS + (uint32_t)(to - from) * 1000u / PACER_RAMP_CS_PER_S;
    if (step_total_ms > 0 && lead > step_total_ms / 2) lead = step_total_ms / 2;
    return lead;
}

static void start_warning(pacer_t *p, uint16_t cs, bool for_next, uint32_t step, uint32_t now)
{
    p->warn_active = true;
    p->warn_for_next = for_next;
    p->warn_start_ms = now;
    p->warn_cs = cs;
    p->warn_ref_cs = cs;
    p->warn_step = step;
}

static void do_send(pacer_t *p, pacer_out_t *out, uint16_t cs)
{
    out->send = true;
    out->send_cs = cs;
    p->last_sent_cs = cs;
}

void pacer_tick(pacer_t *p, const pacer_in_t *in, uint32_t now, pacer_out_t *out)
{
    memset(out, 0, sizeof(*out));

    // 1. Une hausse anticipée a déjà été envoyée pour l'étape suivante.
    if (p->presend_active) {
        if (in->step_id == p->presend_step || (int32_t)(in->step_id - p->presend_step) > 0) {
            p->presend_active = false;     // étape atteinte : on reprend la main normalement
        } else {
            if (in->max_cs && p->last_sent_cs > in->max_cs) do_send(p, out, in->max_cs);
            return;                        // on tient la consigne anticipée jusqu'au changement
        }
    }

    // 2. Alerte en cours.
    if (p->warn_active) {
        if (p->warn_for_next && in->step_id == p->warn_step) {
            p->warn_for_next = false;      // Lap en avance : l'alerte vise désormais l'étape en cours
        } else if (p->warn_for_next && in->step_id != p->warn_step - 1) {
            p->warn_active = false;        // étape inattendue : on réévalue
        }
        if (p->warn_active) {
            uint16_t target = p->warn_for_next ? (in->next_valid ? in->next_cs : 0) : in->desired_cs;
            if (!safety_requires_warning(p->last_sent_cs, target) && target <= p->last_sent_cs) {
                p->warn_active = false;    // la hausse n'a plus lieu d'être
            } else {
                // Cible relevée pendant l'alerte : 5 s complètes pour la nouvelle vitesse.
                if (target < p->warn_ref_cs) {
                    p->warn_ref_cs = target;
                } else if (safety_requires_warning(p->warn_ref_cs, target)) {
                    p->warn_ref_cs = target;
                    p->warn_start_ms = now;
                }
                p->warn_cs = target;
                uint32_t el = now - p->warn_start_ms;
                if (el >= SAFETY_WARN_MS) {
                    p->warn_active = false;
                    do_send(p, out, target);
                    if (p->warn_for_next) {
                        out->anticipated = true;
                        p->presend_active = true;
                        p->presend_step = p->warn_step;
                    }
                    return;
                }
                out->warning = true;
                out->warning_left_ms = SAFETY_WARN_MS - el;
                out->warning_cs = target;
                return;
            }
        }
    }

    // 3. Consigne de l'étape en cours.
    if (in->desired_cs != p->last_sent_cs) {
        if (in->desired_cs < p->last_sent_cs || !safety_requires_warning(p->last_sent_cs, in->desired_cs)) {
            do_send(p, out, in->desired_cs);
            return;
        }
        start_warning(p, in->desired_cs, false, in->step_id, now);
        out->warning = true;
        out->warning_left_ms = SAFETY_WARN_MS;
        out->warning_cs = in->desired_cs;
        return;
    }

    // 4. Anticipation de la hausse vers l'étape suivante.
    if (in->next_valid && in->remaining_known && in->next_cs > p->last_sent_cs) {
        uint32_t lead = pacer_lead_ms(p->last_sent_cs, in->next_cs, in->step_total_ms);
        if (safety_requires_warning(p->last_sent_cs, in->next_cs)) {
            if (in->remaining_ms <= lead + SAFETY_WARN_MS) {
                start_warning(p, in->next_cs, true, in->step_id + 1, now);
                out->warning = true;
                out->warning_left_ms = SAFETY_WARN_MS;
                out->warning_cs = in->next_cs;
            }
        } else if (in->remaining_ms <= lead) {
            do_send(p, out, in->next_cs);
            out->anticipated = true;
            p->presend_active = true;
            p->presend_step = in->step_id + 1;
        }
    }
}
