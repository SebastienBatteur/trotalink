// Décodage / encodage FTMS (Fitness Machine Service 0x1826), sans dépendance Bluetooth.
// Formats : FTMS 1.0 + GATT Specification Supplement. Voir CLAUDE.md.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FTMS_UUID_SERVICE        0x1826
#define FTMS_UUID_FEATURE        0x2ACC
#define FTMS_UUID_TREADMILL_DATA 0x2ACD
#define FTMS_UUID_SPEED_RANGE    0x2AD4
#define FTMS_UUID_INCLINE_RANGE  0x2AD5
#define FTMS_UUID_CONTROL_POINT  0x2AD9
#define FTMS_UUID_STATUS         0x2ADA

// Treadmill Data : champs présents selon les flags. Unités FTMS conservées.
typedef struct {
    uint16_t flags;
    bool has_speed;        uint16_t speed_cs;      // 0,01 km/h
    bool has_avg_speed;    uint16_t avg_speed_cs;
    bool has_distance;     uint32_t distance_m;    // uint24
    bool has_incline;      int16_t incline_dp;     // 0,1 %
                           int16_t ramp_angle_dd;  // 0,1 degré
    bool has_elevation;    uint16_t elev_pos_dm, elev_neg_dm;
    bool has_inst_pace;    uint16_t inst_pace;
    bool has_avg_pace;     uint16_t avg_pace;
    bool has_energy;       uint16_t energy_total, energy_per_hour; uint8_t energy_per_min;
    bool has_hr;           uint8_t hr_bpm;         // 0 = pas de capteur
    bool has_met;          uint8_t met_d;
    bool has_elapsed;      uint16_t elapsed_s;
    bool has_remaining;    uint16_t remaining_s;
    bool has_force_power;  int16_t force_n, power_w;
} ftms_treadmill_data_t;

// Retourne false si la longueur ne correspond pas exactement aux flags (message rejeté).
bool ftms_decode_treadmill_data(const uint8_t *buf, size_t len, ftms_treadmill_data_t *out);

typedef struct {
    uint16_t min_cs, max_cs, step_cs;
} ftms_speed_range_t;
bool ftms_decode_speed_range(const uint8_t *buf, size_t len, ftms_speed_range_t *out);

// Supported Inclination Range 0x2AD5 : sint16 min, sint16 max (0,1 %), uint16 pas (0,1 %).
typedef struct {
    int16_t min_dp, max_dp;
    uint16_t step_dp;
} ftms_incline_range_t;
bool ftms_decode_incline_range(const uint8_t *buf, size_t len, ftms_incline_range_t *out);

// Fonctions (Feature, 1er mot) : bit 3 inclinaison ; cibles (2e mot) : bit 1 consigne d'inclinaison.
#define FTMS_FEAT_INCLINE        (1u << 3)
#define FTMS_TARGET_INCLINE      (1u << 1)

typedef struct {
    uint32_t machine, target;
} ftms_feature_t;
bool ftms_decode_feature(const uint8_t *buf, size_t len, ftms_feature_t *out);

// Control Point
enum {
    FTMS_OP_REQUEST_CONTROL = 0x00,
    FTMS_OP_RESET = 0x01,
    FTMS_OP_SET_SPEED = 0x02,
    FTMS_OP_SET_INCLINE = 0x03,
    FTMS_OP_START = 0x07,
    FTMS_OP_STOP_PAUSE = 0x08,
    FTMS_OP_RESPONSE = 0x80,
};
enum { FTMS_STOP = 1, FTMS_PAUSE = 2 };
enum {
    FTMS_RES_SUCCESS = 1,
    FTMS_RES_NOT_SUPPORTED = 2,
    FTMS_RES_INVALID_PARAM = 3,
    FTMS_RES_FAILED = 4,
    FTMS_RES_NOT_PERMITTED = 5,
};

// Encode une commande ; retourne la longueur écrite (buf >= 3 octets).
size_t ftms_cmd_request_control(uint8_t *buf);
size_t ftms_cmd_start(uint8_t *buf);
size_t ftms_cmd_stop_pause(uint8_t *buf, uint8_t param);
size_t ftms_cmd_set_speed(uint8_t *buf, uint16_t speed_cs);
size_t ftms_cmd_set_incline(uint8_t *buf, int16_t incline_dp);

typedef struct {
    uint8_t request_op;
    uint8_t result;
} ftms_cp_response_t;
bool ftms_decode_cp_response(const uint8_t *buf, size_t len, ftms_cp_response_t *out);

// Fitness Machine Status
enum {
    FTMS_ST_RESET = 0x01,
    FTMS_ST_STOPPED_BY_USER = 0x02,   // param 1 = stop, 2 = pause
    FTMS_ST_STOPPED_BY_SAFETY = 0x03,
    FTMS_ST_STARTED_BY_USER = 0x04,
    FTMS_ST_TARGET_SPEED = 0x05,      // uint16 0,01 km/h
    FTMS_ST_TARGET_INCLINE = 0x06,    // sint16 0,1 %
    FTMS_ST_CONTROL_LOST = 0xFF,
};
typedef struct {
    uint8_t op;
    bool has_value;
    int32_t value;
} ftms_status_t;
bool ftms_decode_status(const uint8_t *buf, size_t len, ftms_status_t *out);

const char *ftms_status_name(uint8_t op);

#ifdef __cplusplus
}
#endif
