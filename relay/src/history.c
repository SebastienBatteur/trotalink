// Historique pour les graphiques de la page, gardé par la carte.
#include <string.h>
#include "app.h"

#define HIST_N 2700   // 90 min à un point toutes les 2 s

// Stockage compact (9 octets au lieu de 12 avec l'alignement) : 8 Ko de RAM rendus.
typedef struct __attribute__((packed)) {
    uint32_t t_s;
    uint16_t belt_cs, target_cs;
    uint8_t hr;
} hist_rec_t;
static hist_rec_t s_buf[HIST_N];
static uint32_t s_count;   // nombre total de points ajoutés depuis le reset

void history_reset(void)
{
    s_count = 0;
}

void history_add(const hist_point_t *p)
{
    s_buf[s_count % HIST_N] = (hist_rec_t){p->t_s, p->belt_cs, p->target_cs, p->hr};
    s_count++;
}

int history_get(uint32_t from, hist_point_t *out, int max, uint32_t *next)
{
    uint32_t oldest = s_count > HIST_N ? s_count - HIST_N : 0;
    if (from < oldest) from = oldest;
    int n = 0;
    while (from < s_count && n < max) {
        const hist_rec_t *s = &s_buf[from % HIST_N];
        out[n++] = (hist_point_t){s->t_s, s->belt_cs, s->target_cs, s->hr};
        from++;
    }
    *next = from;
    return n;
}
