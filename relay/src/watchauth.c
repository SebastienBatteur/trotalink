#include "watchauth.h"
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "nvs.h"
#include "sha256.h"
#include "watchstep.h"

#define NS "watch"
static char s_code[33];
static bool s_loaded;

static void load(void)
{
    if (s_loaded) return;
    s_loaded = true;
    nvs_handle_t h;
    s_code[0] = 0;
    if (nvs_open(NS, NVS_READONLY, &h) != ESP_OK) return;
    size_t n = sizeof s_code;
    if (nvs_get_str(h, "code", s_code, &n) != ESP_OK) s_code[0] = 0;
    nvs_close(h);
}

bool watchauth_has_code(void)
{
    app_lock();
    load();
    bool r = s_code[0] != 0;
    app_unlock();
    return r;
}

void watchauth_code(char *out, size_t n)
{
    app_lock();
    load();
    snprintf(out, n, "%s", s_code);
    app_unlock();
}

const char *watchauth_set_code(const char *code)
{
    size_t n = strlen(code);
    if (n && (n < 8 || n > 32)) return "code montre : 8 a 32 caracteres";   // un code déjà choisi plus court reste valable
    for (const char *p = code; *p; p++)
        if (*p < 0x21 || *p > 0x7E) return "code montre : lettres, chiffres et signes sans espace ni accent";
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return "memoire indisponible";
    if (n) nvs_set_str(h, "code", code);
    else nvs_erase_key(h, "code");
    nvs_commit(h);
    nvs_close(h);
    app_lock();
    snprintf(s_code, sizeof s_code, "%s", code);
    s_loaded = true;
    app_unlock();
    relay_watch_reauth();
    app_event(n ? "Code montre enregistre : a saisir dans les parametres du champ « Etape tapis »"
                : "Code montre supprime : toute montre est acceptee");
    return NULL;
}

bool watchauth_check(const uint8_t *nonce, const uint8_t *tag)
{
    uint8_t want[WS_TAG_LEN];
    app_lock();
    load();
    bool has = s_code[0] != 0;
    if (has) ws_auth_tag(s_code, nonce, want);
    app_unlock();
    return has && tl_ct_equal(want, tag, WS_TAG_LEN);
}
