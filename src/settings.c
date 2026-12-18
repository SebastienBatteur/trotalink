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
    s->learn = true;
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) return;
    uint16_t v;
    uint8_t b;
    if (nvs_get_u16(h, "limit", &v) == ESP_OK && v >= 100 && v <= 2500) s->user_limit_cs = v;
    if (nvs_get_u8(h, "wstart", &b) == ESP_OK) s->watch_start = b != 0;
    if (nvs_get_u8(h, "learn", &b) == ESP_OK) s->learn = b != 0;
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
    nvs_set_u8(h, "learn", s->learn ? 1 : 0);
    nvs_set_u16(h, "open", s->open_cs);
    nvs_set_u16(h, "hrmin", s->hr_min_cs);
    nvs_set_u16(h, "hrmax", s->hr_max_cs);
    nvs_commit(h);
    nvs_close(h);
}

// ---------- sel d'identification (spécification d'essai, § 5.1) ----------
// Tiré une fois, gardé par les mises à jour ; effacé seulement par un effacement complet de la flash.

static uint8_t s_salt[16];
static bool s_salt_known;

void ident_salt(uint8_t salt[16])
{
    uint8_t *s = s_salt;
    if (!s_salt_known) {
        nvs_handle_t h;
        size_t sz = sizeof s_salt;
        if (nvs_open("ident", NVS_READWRITE, &h) == ESP_OK) {
            if (nvs_get_blob(h, "salt", s, &sz) != ESP_OK || sz != sizeof s_salt) {
                esp_fill_random(s, sizeof s_salt);
                nvs_set_blob(h, "salt", s, sizeof s_salt);
                nvs_commit(h);
            }
            nvs_close(h);
        } else {
            esp_fill_random(s, sizeof s_salt);   // NVS absente : identifiant valable jusqu'au redémarrage
        }
        s_salt_known = true;
    }
    memcpy(salt, s, sizeof s_salt);
}

// Restauration d'une sauvegarde : le sel revient, pour que les montres retrouvent leurs profils.
bool ident_set_salt(const uint8_t salt[16])
{
    nvs_handle_t h;
    if (nvs_open("ident", NVS_READWRITE, &h) != ESP_OK) return false;
    bool ok = nvs_set_blob(h, "salt", salt, 16) == ESP_OK && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    if (ok) {
        memcpy(s_salt, salt, 16);
        s_salt_known = true;
    }
    return ok;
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

void profiles_load(profiles_t *t, char lock[PROF_ID_LEN])
{
    prof_init(t);
    lock[0] = 0;
    nvs_handle_t h;
    if (nvs_open(NS_PROF, NVS_READONLY, &h) != ESP_OK) return;
    static union {   // ~350 octets : hors pile
        profiles_t t;
        profiles_v2_t v2;
    } r;
    size_t n = sizeof r;
    if (nvs_get_blob(h, "tab", &r, &n) == ESP_OK && !(n == sizeof r.v2 && prof_from_v2(t, &r.v2, n)) &&
        n == sizeof r.t && prof_valid(&r.t))
        *t = r.t;
    n = PROF_ID_LEN;
    if (nvs_get_str(h, "lock", lock, &n) != ESP_OK || !prof_is_watch_id(lock)) lock[0] = 0;
    nvs_close(h);
}

bool profiles_save(const profiles_t *t, const char *lock)
{
    nvs_handle_t h;
    if (nvs_open(NS_PROF, NVS_READWRITE, &h) != ESP_OK) return false;
    esp_err_t a = nvs_set_blob(h, "tab", t, sizeof *t);
    esp_err_t b = lock && lock[0] ? nvs_set_str(h, "lock", lock) : nvs_erase_key(h, "lock");
    if (b == ESP_ERR_NVS_NOT_FOUND) b = ESP_OK;   // rien à effacer
    esp_err_t c = nvs_commit(h);
    nvs_close(h);
    return a == ESP_OK && b == ESP_OK && c == ESP_OK;
}