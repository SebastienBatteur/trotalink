// Relais : journal des séances en flash (components/journal) et heure (téléphone, Internet).
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_http_server.h"
#include "journal.h"

void jlog_start(void);                   // au démarrage, avant le Wi-Fi
void jlog_event(const char *text);       // chaque ligne du journal (relais et carte principale)
void jlog_point(uint16_t belt_cs, uint16_t cmd_cs, uint8_t hr);   // point de l'historique (toutes les 2 s en course)
void jlog_run_start(void);               // départ d'une course (HIST_RESET) : nouvelle séance s'il y a eu des points
void jlog_tick(void);                    // 1 fois par seconde : effacement d'avance, heure par Internet
bool jlog_erase(void);                   // remise à zéro complète ; false si un secteur reste lisible
// Remise à zéro complète du relais : marque du journal, journal, puis toute la NVS (voir jr_factory).
jr_reset_t jlog_factory_reset(void);
// Heure donnée par la page (s depuis 1970) : prise si Internet ne l'a pas donnée.
void jlog_page_time(uint32_t epoch);
uint32_t jlog_epoch(void);               // heure du relais, 0 si inconnue
void jlog_sta_up(bool up);               // Wi-Fi maison connecté ou non (heure par Internet)
// Pages : liste des séances (JSON) ; séances choisies (texte, une ligne par enregistrement).
esp_err_t jlog_send_list(httpd_req_t *r);
esp_err_t jlog_send_segments(httpd_req_t *r, const char *ids);
