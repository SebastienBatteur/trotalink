#include "profiles.h"
#include <string.h>

void prof_init(profiles_t *t)
{
    memset(t, 0, sizeof *t);
    t->version = PROF_VERSION;
}

bool prof_is_watch_id(const char *id)
{
    if (!id || id[0] != 'm' || id[1] != '-') return false;
    size_t n = strlen(id);
    if (n < 3 || n >= PROF_ID_LEN) return false;
    for (size_t i = 2; i < n; i++) {
        char c = id[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return true;
}

static bool speed_ok(uint16_t cs) { return cs >= 100 && cs <= 2500; }

static bool values_ok(uint16_t limit_cs, uint16_t open_cs, uint16_t hr_min_cs, uint16_t hr_max_cs)
{
    return (limit_cs == 0 || speed_ok(limit_cs)) && open_cs >= 100 && open_cs <= 2000 && speed_ok(hr_min_cs) &&
           speed_ok(hr_max_cs) && hr_min_cs <= hr_max_cs;
}

static bool name_ok(const char *s)
{
    size_t n = strnlen(s, PROF_NAME_MAX + 1);
    if (n == 0 || n > PROF_NAME_MAX) return false;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c < 0x20 || c == 0x7F || c == '"' || c == '\\' || c == '<' || c == '>' || c == '&') return false;
    }
    return true;
}

bool prof_valid(const profiles_t *t)
{
    if (t->version != PROF_VERSION || t->n > PROF_MAX) return false;
    for (int i = 0; i < t->n; i++) {
        const profile_t *p = &t->p[i];
        if (memchr(p->id, 0, sizeof p->id) == NULL || memchr(p->name, 0, sizeof p->name) == NULL) return false;
        if (!prof_is_watch_id(p->id) || !name_ok(p->name)) return false;
        if (!values_ok(p->limit_cs, p->open_cs, p->hr_min_cs, p->hr_max_cs) || !hrl_valid(&p->learn)) return false;
        for (int j = 0; j < i; j++)
            if (!strcmp(t->p[j].id, p->id)) return false;
    }
    return true;
}

int prof_find(const profiles_t *t, const char *id)
{
    if (!id || !id[0]) return -1;
    for (int i = 0; i < t->n; i++)
        if (!strcmp(t->p[i].id, id)) return i;
    return -1;
}

int prof_use(profiles_t *t, const char *id, const char *name, const prof_defaults_t *d, bool *created,
             char *evicted)
{
    *created = false;
    if (evicted) evicted[0] = 0;
    if (!prof_is_watch_id(id)) return -1;
    int i = prof_find(t, id);
    if (i < 0) {
        if (t->n == PROF_MAX) {   // le moins récemment utilisé laisse sa place
            int old = 0;
            for (int k = 1; k < t->n; k++)
                if (t->p[k].used < t->p[old].used) old = k;
            if (evicted) memcpy(evicted, t->p[old].name, PROF_NAME_MAX + 1);
            prof_remove(t, old);
        }
        i = t->n++;
        profile_t *p = &t->p[i];
        memset(p, 0, sizeof *p);
        strcpy(p->id, id);
        if (!prof_set_name(p, name)) strcpy(p->name, "Montre");
        p->open_cs = d->open_cs;
        p->hr_min_cs = d->hr_min_cs;
        p->hr_max_cs = d->hr_max_cs;
        if (!values_ok(0, p->open_cs, p->hr_min_cs, p->hr_max_cs)) {
            p->open_cs = 400;
            p->hr_min_cs = 400;
            p->hr_max_cs = 1200;
        }
        *created = true;
    }
    t->p[i].used = ++t->clock;
    return i;
}

bool prof_remove(profiles_t *t, int i)
{
    if (i < 0 || i >= t->n) return false;
    for (int k = i; k + 1 < t->n; k++) t->p[k] = t->p[k + 1];
    t->n--;
    memset(&t->p[t->n], 0, sizeof t->p[t->n]);
    return true;
}

bool prof_set_values(profile_t *p, uint16_t limit_cs, uint16_t open_cs, uint16_t hr_min_cs, uint16_t hr_max_cs)
{
    if (!values_ok(limit_cs, open_cs, hr_min_cs, hr_max_cs)) return false;
    p->limit_cs = limit_cs;
    p->open_cs = open_cs;
    p->hr_min_cs = hr_min_cs;
    p->hr_max_cs = hr_max_cs;
    return true;
}

bool prof_set_name(profile_t *p, const char *name)
{
    char out[PROF_NAME_MAX + 1];
    size_t o = 0;
    const unsigned char *s = (const unsigned char *)(name ? name : "");
    while (*s == ' ') s++;
    while (*s) {
        unsigned char c = *s;
        size_t len = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 0;
        if (len == 0) {   // octet de suite isolé ou invalide : ignoré
            s++;
            continue;
        }
        bool whole = true;
        for (size_t k = 1; k < len; k++)
            if ((s[k] & 0xC0) != 0x80) whole = false;
        if (!whole) {
            s++;
            continue;
        }
        bool bad = len == 1 && (c < 0x20 || c == 0x7F || c == '"' || c == '\\' || c == '<' || c == '>' || c == '&');
        if (!bad) {
            if (o + len > PROF_NAME_MAX) break;
            memcpy(out + o, s, len);
            o += len;
        }
        s += len;
    }
    while (o > 0 && out[o - 1] == ' ') o--;
    if (o == 0) return false;
    out[o] = 0;
    memcpy(p->name, out, o + 1);
    return true;
}

uint16_t prof_limit(uint16_t box_limit_cs, const profile_t *p)
{
    if (p && p->limit_cs && p->limit_cs < box_limit_cs) return p->limit_cs;
    return box_limit_cs;
}


bool prof_auto_tick(prof_auto_t *a, const prof_auto_in_t *in, int *avg)
{
    if (!in->armed || !in->field) {
        a->on = false;
        return false;
    }
    if (!a->on || in->seq != a->seq) {   // nouvelle connexion (ou nouvel armement) : on recommence
        a->on = true;
        a->done = false;
        a->seq = in->seq;
        a->since = in->now;
        a->sum = 0;
        a->n = 0;
    }
    if (in->rssi < 0) {
        a->sum += in->rssi;
        a->n++;
    }
    if (a->done || in->now - a->since < PROF_AUTO_LOOK_MS || a->n < 5) return false;
    int m = (int)(a->sum / (int32_t)a->n);
    *avg = m;
    a->done = true;
    return m < PROF_AUTO_FAR_DBM || (in->stale_timer && m < PROF_AUTO_NEAR_DBM);
}