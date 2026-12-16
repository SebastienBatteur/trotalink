// Modèle du footpod : vitesse réelle estimée de la bande (rampe), distance, cadence,
// encodage RSC (0x1814). Sans dépendance Bluetooth.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FP_RAMP_CS_PER_S   45      // 0,45 km/h par seconde (mesuré sur le T900D)
#define FP_DATA_TIMEOUT_MS 2000    // tapis muet -> vitesse 0
#define FP_RUNNING_CS      700     // statut « course » au-dessus de 7 km/h

#define RSC_UUID_SERVICE     0x1814
#define RSC_UUID_MEASUREMENT 0x2A53
#define RSC_UUID_FEATURE     0x2A54
#define RSC_UUID_LOCATION    0x2A5D
#define RSC_UUID_CONTROL     0x2A55
#define RSC_FEATURES         0x0006  // distance totale + statut marche/course

typedef struct {
    bool initialized;
    bool have_data;
    uint32_t last_tick_ms;
    uint32_t last_data_ms;
    uint16_t target_cs;    // consigne rapportée par le tapis
    float est_cs;          // vitesse estimée de la bande
    double distance_m;
} footpod_model_t;

void fp_init(footpod_model_t *m);
// Nouvelle vitesse lue sur le tapis (c'est la consigne, pas la vitesse de bande).
void fp_on_treadmill_speed(footpod_model_t *m, uint32_t now_ms, uint16_t speed_cs);
// Le tapis est déconnecté : vitesse 0 immédiatement.
void fp_on_disconnect(footpod_model_t *m);
// Fait avancer la rampe et la distance jusqu'à now.
void fp_tick(footpod_model_t *m, uint32_t now_ms);

uint16_t fp_speed_cs(const footpod_model_t *m);
uint32_t fp_distance_dm(const footpod_model_t *m);  // 0,1 m
uint8_t fp_cadence_spm(uint16_t speed_cs);           // pas par minute (deux jambes)
void fp_reset_distance(footpod_model_t *m);

// Encode une RSC Measurement (vitesse, cadence par jambe, distance). Retourne la longueur (8).
size_t fp_encode_rsc(uint8_t *buf, uint16_t speed_cs, uint8_t cadence_spm, uint32_t distance_dm);

#ifdef __cplusplus
}
#endif
