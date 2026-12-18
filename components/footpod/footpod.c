#include "footpod.h"
#include <math.h>
#include <string.h>

void fp_init(footpod_model_t *m)
{
    memset(m, 0, sizeof(*m));
}

void fp_on_treadmill_speed(footpod_model_t *m, uint32_t now, uint16_t speed_cs)
{
    fp_tick(m, now);
    m->target_cs = speed_cs;
    m->have_data = true;
    m->last_data_ms = now;
}

void fp_on_disconnect(footpod_model_t *m)
{
    m->have_data = false;
    m->target_cs = 0;
    m->est_cs = 0;
}

void fp_tick(footpod_model_t *m, uint32_t now)
{
    if (!m->initialized) {
        m->initialized = true;
        m->last_tick_ms = now;
        return;
    }
    uint32_t dt_ms = now - m->last_tick_ms;
    // Rien à faire, ou heure lue juste avant un appel d'une autre tâche : un retour d'1 ms ne doit pas passer
    // pour 49 jours de silence du tapis (vitesse remise à 0).
    if ((int32_t)dt_ms <= 0) return;
    if (dt_ms > 5000) dt_ms = 5000;   // garde-fou après une longue pause du tick
    m->last_tick_ms = now;

    if (m->have_data && (now - m->last_data_ms) > FP_DATA_TIMEOUT_MS) {
        m->have_data = false;
        m->target_cs = 0;
        m->est_cs = 0;
    }

    float before = m->est_cs;
    float target = m->have_data ? (float)m->target_cs : 0.0f;
    float max_step = FP_RAMP_CS_PER_S * (float)dt_ms / 1000.0f;
    float diff = target - m->est_cs;
    if (fabsf(diff) <= max_step) m->est_cs = target;
    else m->est_cs += (diff > 0 ? max_step : -max_step);

    // Distance sur la vitesse moyenne de l'intervalle (km/h centièmes -> m/s).
    float avg_cs = (before + m->est_cs) / 2.0f;
    m->distance_m += (double)avg_cs / 100.0 / 3.6 * (double)dt_ms / 1000.0;
}

uint16_t fp_speed_cs(const footpod_model_t *m)
{
    return (uint16_t)lroundf(m->est_cs);
}

uint32_t fp_distance_dm(const footpod_model_t *m)
{
    return (uint32_t)(m->distance_m * 10.0);
}

void fp_reset_distance(footpod_model_t *m)
{
    m->distance_m = 0;
}

uint8_t fp_cadence_spm(uint16_t speed_cs)
{
    if (speed_cs < 100) return 0;   // < 1 km/h : pas de foulée
    float c = 66.0f + 9.5f * (float)speed_cs / 100.0f;
    if (c > 230) c = 230;
    return (uint8_t)lroundf(c);
}

size_t fp_encode_rsc(uint8_t *b, uint16_t speed_cs, uint8_t cadence_spm, uint32_t distance_dm)
{
    uint8_t flags = 0x02;                       // distance totale présente
    if (speed_cs >= FP_RUNNING_CS) flags |= 0x04;  // course
    // km/h * 100 -> m/s * 256 : cs * 256 / 360
    uint32_t v = ((uint32_t)speed_cs * 256u + 180u) / 360u;
    if (v > 0xFFFF) v = 0xFFFF;
    b[0] = flags;
    b[1] = (uint8_t)(v & 0xFF);
    b[2] = (uint8_t)(v >> 8);
    b[3] = (uint8_t)((cadence_spm + 1) / 2);    // par jambe : la montre double
    b[4] = (uint8_t)(distance_dm & 0xFF);
    b[5] = (uint8_t)((distance_dm >> 8) & 0xFF);
    b[6] = (uint8_t)((distance_dm >> 16) & 0xFF);
    b[7] = (uint8_t)((distance_dm >> 24) & 0xFF);
    return 8;
}
