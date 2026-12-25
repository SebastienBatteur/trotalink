// Bluetooth de la carte principale (NimBLE) : tapis FTMS, footpod RSC, FC de la montre.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "host/ble_gap.h"

// ble_core.c
void ble_start(void);
extern uint8_t g_own_addr_type;
// Mise à jour : coupe toutes les liaisons, l'annonce et la recherche ; false : tout reprend.
void ble_set_quiet(bool on);
bool ble_quiet(void);

// ble_treadmill.c
void tm_scan_start(void);
void tm_quiet(void);
void tm_cmd_start(void);
void tm_cmd_pause(void);
void tm_cmd_speed(uint16_t cs);
void tm_cmd_incline(int16_t dp);
void tm_cmd_request_control(void);
void tm_stop_now(void);              // vide la file et envoie l'arrêt en premier
bool tm_speed_queued(void);          // consigne de vitesse encore dans la file
void tm_stop_settled(bool console);  // arrêt confirmé, ou (console) geste à la console : ne plus le renvoyer
void tm_pump(uint32_t now);          // tâche de contrôle, hors verrou
void tm_force_disconnect(void);      // test : coupe la liaison avec le tapis
bool tm_busy(void);

// ble_footpod.c
int fp_gatt_init(void);
void fp_adv_start(void);
void fp_quiet(void);
void fp_notify(uint16_t speed_cs, uint8_t cadence_spm, uint32_t distance_dm);
void fp_disconnect_watch(void);

// ble_hr.c : FC lue sur la liaison ouverte par la montre
void hr_on_watch_connected(uint16_t conn, uint32_t now);
void hr_on_watch_encrypted(uint32_t now);
void hr_on_watch_disconnected(void);
void hr_on_notify(const struct ble_gap_event *ev);
void hr_tick(uint32_t now);
