#include <string.h>
#include "app.h"
#include "esp_random.h"
#include "nvs.h"

#define NS "tapis"

void settings_load(settings_t *s)
{
    s->user_limit_cs = SAFETY_DEFAULT_LIMIT_CS;
    s->watch_start = false;
    s->open_cs = 400;
    s->hr_min_cs = 400;
    s->hr_max_cs = 1200;
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) return;
    uint16_t v;
    uint8_t b;
    if (nvs_get_u16(h, "limit", &v) == ESP_OK && v >= 100 && v <= 2500) s->user_limit_cs = v;
    if (nvs_get_u8(h, "wstart", &b) == ESP_OK) s->watch_start = b != 0;
    if (nvs_get_u16(h, "open", &v) == ESP_OK && v >= 100 && v <= 2000) s->open_cs = v;
    if (nvs_get_u16(h, "hrmin", &v) == ESP_OK && v >= 100 && v <= 2500) s->hr_min_cs = v;
    if (nvs_get_u16(h, "hrmax", &v) == ESP_OK && v >= 100 && v <= 2500) s->hr_max_cs = v;
    if (s->hr_max_cs < s->hr_min_cs) s->hr_max_cs = s->hr_min_cs;
    nvs_close(h);
}

void settings_save(const settings_t *s)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_u16(h, "limit", s->user_limit_cs);
    nvs_set_u8(h, "wstart", s->watch_start ? 1 : 0);
    nvs_set_u16(h, "open", s->open_cs);
    nvs_set_u16(h, "hrmin", s->hr_min_cs);
    nvs_set_u16(h, "hrmax", s->hr_max_cs);
    nvs_commit(h);
    nvs_close(h);
}

// ---------- sel d'identification (spécification d'essai, § 5.1) ----------
// Tiré une fois, gardé par les mises à jour ; effacé seulement par un effacement complet de la flash.

void ident_salt(uint8_t salt[16])
{
    static uint8_t s[16];
    static bool known;
    if (!known) {
        nvs_handle_t h;
        size_t n = sizeof s;
        if (nvs_open("ident", NVS_READWRITE, &h) == ESP_OK) {
            if (nvs_get_blob(h, "salt", s, &n) != ESP_OK || n != sizeof s) {
                esp_fill_random(s, sizeof s);
                nvs_set_blob(h, "salt", s, sizeof s);
                nvs_commit(h);
            }
            nvs_close(h);
            known = true;
        } else {
            esp_fill_random(s, sizeof s);   // NVS absente : identifiant valable jusqu'au redémarrage
            known = true;
        }
    }
    memcpy(salt, s, sizeof s);
}

// ---------- parcours ----------

#define NS_CRS "course"

void course_store_load(course_t *c)
{
    crs_params_t par;
    crs_default_params(&par);
    nvs_handle_t h;
    if (nvs_open(NS_CRS, NVS_READONLY, &h) != ESP_OK) {
        crs_init(c, &par);
        return;
    }
    uint8_t b;
    int16_t v;
    uint32_t u;
    if (nvs_get_u8(h, "scale", &b) == ESP_OK && b <= 200) par.scale_pc = b;
    if (nvs_get_i16(h, "max", &v) == ESP_OK && v >= 0 && v <= 400) par.max_dp = v;
    if (nvs_get_u32(h, "start", &u) == ESP_OK) par.start_m = u;
    if (nvs_get_u8(h, "on", &b) == ESP_OK) par.enabled = b != 0;
    crs_init(c, &par);
    static crs_profile_t p;   // 2 Ko : hors pile
    size_t n = sizeof p;
    if (nvs_get_blob(h, "prof", &p, &n) == ESP_OK && n == sizeof p && p.n > 0 && p.n <= CRS_MAX_PTS && p.step_m >= 5)
        crs_load(c, &p, 0);
    nvs_close(h);
}

void course_store_save_profile(const crs_profile_t *p)
{
    nvs_handle_t h;
    if (nvs_open(NS_CRS, NVS_READWRITE, &h) != ESP_OK) return;
    if (p) nvs_set_blob(h, "prof", p, sizeof *p);
    else nvs_erase_key(h, "prof");
    nvs_commit(h);
    nvs_close(h);
}

void course_store_save_params(const crs_params_t *par)
{
    nvs_handle_t h;
    if (nvs_open(NS_CRS, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_u8(h, "scale", par->scale_pc);
    nvs_set_i16(h, "max", par->max_dp);
    nvs_set_u32(h, "start", par->start_m);
    nvs_set_u8(h, "on", par->enabled ? 1 : 0);
    nvs_commit(h);
    nvs_close(h);
}


// ---------- profils par montre ----------

#define NS_PROF "prof"

void profiles_load(profiles_t *t, char lock[PROF_ID_LEN], bool *autosel)
{
    prof_init(t);
    lock[0] = 0;
    *autosel = false;
    nvs_handle_t h;
    if (nvs_open(NS_PROF, NVS_READONLY, &h) != ESP_OK) return;
    static profiles_t r;   // ~330 octets : hors pile
    size_t n = sizeof r;
    if (nvs_get_blob(h, "tab", &r, &n) == ESP_OK && n == sizeof r && prof_valid(&r)) *t = r;
    n = PROF_ID_LEN;
    if (nvs_get_str(h, "lock", lock, &n) != ESP_OK || !prof_is_watch_id(lock)) {
        *autosel = n == 5 && !strcmp(lock, "auto");
        lock[0] = 0;
    }
    nvs_close(h);
}

void profiles_save(const profiles_t *t, const char *lock, bool autosel)
{
    nvs_handle_t h;
    if (nvs_open(NS_PROF, NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_blob(h, "tab", t, sizeof *t);
    if (autosel) nvs_set_str(h, "lock", "auto");
    else if (lock && lock[0]) nvs_set_str(h, "lock", lock);
    else nvs_erase_key(h, "lock");
    nvs_commit(h);
    nvs_close(h);
}