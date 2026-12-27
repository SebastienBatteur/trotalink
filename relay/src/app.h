// Relais : services communs (verrou, horloge, journal, historique).
// Le journal mêle les événements du relais et ceux reçus de la carte principale.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RELAY_VERSION 0x0200   // 2.0 : Wi-Fi, page web et mises à jour sur le relais

void app_lock(void);
void app_unlock(void);
uint32_t app_now_ms(void);
void app_event(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void app_event_long(const char *title, const char *text);   // motif d'un échec, en entier
void app_event_text(const char *text);       // événement de la carte principale
size_t app_log_json(char *out, size_t n);    // 40 derniers événements : [[t_ms,"texte"],...]
uint32_t app_event_seq(void);
void app_last_event(char *out, size_t n);

// Historique pour les graphiques (points envoyés par la carte principale toutes les 2 s).
typedef struct {
    uint32_t t_s;
    uint16_t belt_cs, target_cs;
    uint8_t hr;
    uint8_t hr_lo, hr_hi;   // fourchette de FC de l'étape (0 : pas de cible FC ; égales : cible seule)
} hist_point_t;
void history_reset(void);
void history_add(const hist_point_t *p);
// Copie les points d'indice >= from ; retourne le nombre copié, *next = indice suivant.
int history_get(uint32_t from, hist_point_t *out, int max, uint32_t *next);
// Fourchettes de FC successives : une entrée à chaque changement (0-0 : plus de cible FC).
typedef struct __attribute__((packed)) {
    uint32_t t_s;
    uint8_t lo, hi;
} hist_goal_t;
#define HIST_GOALS 92   // 90 min de points, une étape par minute : 91 au plus, la première déjà entamée
int history_goals(const hist_goal_t **out);   // de la plus ancienne à la plus récente, à lire sous app_lock

// Champ de données connecté et authentifié par le code montre (main.c).
bool relay_watch_authed(void);
void relay_watch_reauth(void);   // code montre changé : réauthentification
extern volatile bool g_ble_connected;
// Arrête le Bluetooth pour libérer sa mémoire (mise à jour GitHub, suivie d'un redémarrage).
void relay_ble_stop(void);
// Déconnecte le champ connecté et refuse sa reconnexion 60 s (montre non suivie).
void relay_field_refuse(uint8_t seq);   // n° de la connexion visée (0 : celle du moment)
extern volatile uint8_t g_ble_conn_seq;
