#include "ftms.h"
#include <string.h>

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t rd24(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16); }
static uint32_t rd32(const uint8_t *p) { return rd24(p) | ((uint32_t)p[3] << 24); }

bool ftms_decode_treadmill_data(const uint8_t *buf, size_t len, ftms_treadmill_data_t *o)
{
    if (!buf || !o || len < 2) return false;
    memset(o, 0, sizeof(*o));
    uint16_t f = rd16(buf);
    o->flags = f;

    // Longueur attendue d'après les flags, vérifiée avant toute lecture.
    size_t need = 2;
    if (!(f & (1u << 0))) need += 2;      // vitesse instantanée (bit 0 inversé)
    if (f & (1u << 1)) need += 2;         // vitesse moyenne
    if (f & (1u << 2)) need += 3;         // distance uint24
    if (f & (1u << 3)) need += 4;         // inclinaison + angle
    if (f & (1u << 4)) need += 4;         // dénivelés
    if (f & (1u << 5)) need += 2;         // allure instantanée (GSS : uint16)
    if (f & (1u << 6)) need += 2;         // allure moyenne
    if (f & (1u << 7)) need += 5;         // énergie
    if (f & (1u << 8)) need += 1;         // FC
    if (f & (1u << 9)) need += 1;         // MET
    if (f & (1u << 10)) need += 2;        // temps écoulé
    if (f & (1u << 11)) need += 2;        // temps restant
    if (f & (1u << 12)) need += 4;        // force + puissance
    if (f & 0xE000) return false;         // bits réservés : format inconnu
    if (len != need) return false;

    const uint8_t *p = buf + 2;
    if (!(f & (1u << 0))) { o->has_speed = true; o->speed_cs = rd16(p); p += 2; }
    if (f & (1u << 1)) { o->has_avg_speed = true; o->avg_speed_cs = rd16(p); p += 2; }
    if (f & (1u << 2)) { o->has_distance = true; o->distance_m = rd24(p); p += 3; }
    if (f & (1u << 3)) {
        o->has_incline = true;
        o->incline_dp = (int16_t)rd16(p);
        o->ramp_angle_dd = (int16_t)rd16(p + 2);
        p += 4;
    }
    if (f & (1u << 4)) {
        o->has_elevation = true;
        o->elev_pos_dm = rd16(p);
        o->elev_neg_dm = rd16(p + 2);
        p += 4;
    }
    if (f & (1u << 5)) { o->has_inst_pace = true; o->inst_pace = rd16(p); p += 2; }
    if (f & (1u << 6)) { o->has_avg_pace = true; o->avg_pace = rd16(p); p += 2; }
    if (f & (1u << 7)) {
        o->has_energy = true;
        o->energy_total = rd16(p);
        o->energy_per_hour = rd16(p + 2);
        o->energy_per_min = p[4];
        p += 5;
    }
    if (f & (1u << 8)) { o->has_hr = true; o->hr_bpm = *p++; }
    if (f & (1u << 9)) { o->has_met = true; o->met_d = *p++; }
    if (f & (1u << 10)) { o->has_elapsed = true; o->elapsed_s = rd16(p); p += 2; }
    if (f & (1u << 11)) { o->has_remaining = true; o->remaining_s = rd16(p); p += 2; }
    if (f & (1u << 12)) {
        o->has_force_power = true;
        o->force_n = (int16_t)rd16(p);
        o->power_w = (int16_t)rd16(p + 2);
        p += 4;
    }
    return true;
}

bool ftms_decode_speed_range(const uint8_t *buf, size_t len, ftms_speed_range_t *o)
{
    if (!buf || !o || len != 6) return false;
    o->min_cs = rd16(buf);
    o->max_cs = rd16(buf + 2);
    o->step_cs = rd16(buf + 4);
    return o->max_cs >= o->min_cs && o->max_cs > 0;
}

bool ftms_decode_incline_range(const uint8_t *buf, size_t len, ftms_incline_range_t *o)
{
    if (!buf || !o || len != 6) return false;
    o->min_dp = (int16_t)rd16(buf);
    o->max_dp = (int16_t)rd16(buf + 2);
    o->step_dp = rd16(buf + 4);
    return o->max_dp > o->min_dp;
}

bool ftms_decode_feature(const uint8_t *buf, size_t len, ftms_feature_t *o)
{
    if (!buf || !o || len != 8) return false;
    o->machine = rd32(buf);
    o->target = rd32(buf + 4);
    return true;
}

size_t ftms_cmd_request_control(uint8_t *b) { b[0] = FTMS_OP_REQUEST_CONTROL; return 1; }
size_t ftms_cmd_start(uint8_t *b) { b[0] = FTMS_OP_START; return 1; }
size_t ftms_cmd_stop_pause(uint8_t *b, uint8_t param)
{
    b[0] = FTMS_OP_STOP_PAUSE;
    b[1] = param;
    return 2;
}
size_t ftms_cmd_set_speed(uint8_t *b, uint16_t s)
{
    b[0] = FTMS_OP_SET_SPEED;
    b[1] = (uint8_t)(s & 0xFF);
    b[2] = (uint8_t)(s >> 8);
    return 3;
}
size_t ftms_cmd_set_incline(uint8_t *b, int16_t i)
{
    b[0] = FTMS_OP_SET_INCLINE;
    b[1] = (uint8_t)((uint16_t)i & 0xFF);
    b[2] = (uint8_t)((uint16_t)i >> 8);
    return 3;
}

bool ftms_decode_cp_response(const uint8_t *buf, size_t len, ftms_cp_response_t *o)
{
    if (!buf || !o || len < 3 || buf[0] != FTMS_OP_RESPONSE) return false;
    o->request_op = buf[1];
    o->result = buf[2];
    return true;
}

bool ftms_decode_status(const uint8_t *buf, size_t len, ftms_status_t *o)
{
    if (!buf || !o || len < 1) return false;
    memset(o, 0, sizeof(*o));
    o->op = buf[0];
    switch (o->op) {
    case FTMS_ST_STOPPED_BY_USER:
        if (len < 2) return false;
        o->has_value = true;
        o->value = buf[1];
        return true;
    case FTMS_ST_TARGET_SPEED:
        if (len < 3) return false;
        o->has_value = true;
        o->value = rd16(buf + 1);
        return true;
    case FTMS_ST_TARGET_INCLINE:
        if (len < 3) return false;
        o->has_value = true;
        o->value = (int16_t)rd16(buf + 1);
        return true;
    default:
        return true;   // les autres codes sont transmis tels quels
    }
}

const char *ftms_status_name(uint8_t op)
{
    switch (op) {
    case FTMS_ST_RESET: return "reset";
    case FTMS_ST_STOPPED_BY_USER: return "arret/pause console";
    case FTMS_ST_STOPPED_BY_SAFETY: return "cle de securite";
    case FTMS_ST_STARTED_BY_USER: return "demarrage console";
    case FTMS_ST_TARGET_SPEED: return "consigne vitesse";
    case FTMS_ST_TARGET_INCLINE: return "consigne inclinaison";
    case FTMS_ST_CONTROL_LOST: return "controle perdu";
    default: return "autre";
    }
}
