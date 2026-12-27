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
static hist_goal_t s_goal[HIST_GOALS];
static int s_goals;

void history_reset(void)
{
    s_count = 0;
    s_goals = 0;
}

void history_add(const hist_point_t *p)
{
    s_buf[s_count % HIST_N] = (hist_rec_t){p->t_s, p->belt_cs, p->target_cs, p->hr};
    s_count++;
    const hist_goal_t *last = s_goals ? &s_goal[s_goals - 1] : NULL;
    if (last ? last->lo == p->hr_lo && last->hi == p->hr_hi : !p->hr_lo) return;
    // Fourchettes finies avant le plus ancien point gardé : oubliées. Tableau plein (étapes de moins d'une minute) :
    // la plus ancienne laisse sa place.
    uint32_t oldest = s_buf[s_count > HIST_N ? s_count % HIST_N : 0].t_s;
    int drop = 0;
    while (drop + 1 < s_goals && s_goal[drop + 1].t_s <= oldest) drop++;
    if (!drop && s_goals == HIST_GOALS) drop = 1;
    s_goals -= drop;
    memmove(s_goal, s_goal + drop, sizeof s_goal[0] * (size_t)s_goals);
    s_goal[s_goals++] = (hist_goal_t){p->t_s, p->hr_lo, p->hr_hi};
}

int history_goals(const hist_goal_t **out)
{
    *out = s_goal;
    return s_goals;
}

int history_get(uint32_t from, hist_point_t *out, int max, uint32_t *next)
{
    uint32_t oldest = s_count > HIST_N ? s_count - HIST_N : 0;
    if (from < oldest) from = oldest;
    int n = 0;
    while (from < s_count && n < max) {
        const hist_rec_t *s = &s_buf[from % HIST_N];
        out[n++] = (hist_point_t){.t_s = s->t_s, .belt_cs = s->belt_cs, .target_cs = s->target_cs, .hr = s->hr};
        from++;
    }
    *next = from;
    return n;
}
