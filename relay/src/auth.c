#include "auth.h"
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nvs.h"
#include "pageauth.h"
#include "sha256.h"

#define NS "auth"
#define MAX_CHAL 8             // défis en attente (plusieurs appareils à la fois)
#define CHAL_MS 120000
#define CTR_SAVE_MS 60000ULL   // compteur écrit en flash au plus une fois par minute et par appareil
#define DEV_IDLE_MS (90ULL * 24 * 3600 * 1000)   // appareil oublié après 90 jours sans servir

static SemaphoreHandle_t s_lock;
static bool s_loaded, s_has;
// H = dérivation du code (pageauth.h) : la page la recalcule, le relais ne voit jamais le code.
static uint8_t s_salt[PA_SALT_LEN], s_hash[PA_KEY_LEN];
static int s_fails;
static uint32_t s_locked_until;

// Appareil autorisé. En flash : tout sauf « last » (on garde « saved », le dernier compteur écrit).
typedef struct {
    uint8_t id[PA_DEV_LEN];
    uint8_t k[PA_KEY_LEN];
    uint64_t saved;   // compteur écrit en flash
    char name[24];
} dev_rec_t;
static dev_rec_t s_dev[AUTH_MAX_DEV];
static uint64_t s_last[AUTH_MAX_DEV];   // dernier compteur accepté (RAM)
static int s_ndev;

// Requête acceptée par le dernier auth_check (le serveur web traite une requête à la fois).
static uint8_t s_req_k[PA_KEY_LEN];
static char s_req_ctr[24];
static bool s_req_ok;

static struct {
    uint8_t nonce[PA_NONCE_LEN], nsalt[PA_SALT_LEN];
    uint32_t t;
    bool live;
} s_ch[MAX_CHAL];
static int s_ch_next;

static void load(void)
{
    if (s_loaded) return;
    s_loaded = true;
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return;
    size_t n = sizeof s_salt, m = sizeof s_hash, d = sizeof s_dev;
    s_has = nvs_get_blob(h, "salt", s_salt, &n) == ESP_OK && n == sizeof s_salt &&
            nvs_get_blob(h, "hash", s_hash, &m) == ESP_OK && m == sizeof s_hash;
    if (nvs_get_blob(h, "dev", s_dev, &d) == ESP_OK && d % sizeof(dev_rec_t) == 0) s_ndev = (int)(d / sizeof(dev_rec_t));
    // Après un redémarrage, un compteur accepté peut dépasser celui écrit d'au plus CTR_SAVE_MS.
    for (int i = 0; i < s_ndev; i++) s_last[i] = s_dev[i].saved ? s_dev[i].saved + CTR_SAVE_MS : 0;   // 0 : jamais servi
    // Jetons des versions d'avant (rejouables) : abandonnés, chaque appareil ressaisit le code.
    if (nvs_erase_key(h, "tok") == ESP_OK) nvs_commit(h);
    nvs_close(h);
}

static bool save(void)
{
    nvs_handle_t h;
    if (nvs_open(NS, NVS_READWRITE, &h) != ESP_OK) return false;
    bool ok = true;
    if (s_has) {
        nvs_set_blob(h, "salt", s_salt, sizeof s_salt);
        nvs_set_blob(h, "hash", s_hash, sizeof s_hash);
    } else {
        nvs_erase_key(h, "salt");
        nvs_erase_key(h, "hash");
    }
    if (s_ndev) ok = nvs_set_blob(h, "dev", s_dev, (size_t)s_ndev * sizeof(dev_rec_t)) == ESP_OK;
    else nvs_erase_key(h, "dev");
    if (nvs_commit(h) != ESP_OK) ok = false;
    nvs_close(h);
    return ok;
}

static void lock(void)
{
    if (!s_lock) s_lock = xSemaphoreCreateMutex();   // premier appel : tâche du serveur web
    xSemaphoreTake(s_lock, portMAX_DELAY);
    load();
}
static void unlock(void) { xSemaphoreGive(s_lock); }

static void to_hex(const uint8_t *b, int n, char *out)
{
    for (int i = 0; i < n; i++) sprintf(out + 2 * i, "%02x", b[i]);
}

static int find_dev(const char *hex)
{
    uint8_t id[PA_DEV_LEN];
    if (!hex || !pa_from_hex(hex, id, PA_DEV_LEN)) return -1;
    for (int i = 0; i < s_ndev; i++)
        if (!memcmp(s_dev[i].id, id, PA_DEV_LEN)) return i;
    return -1;
}

static void remove_dev(int i)
{
    memmove(&s_dev[i], &s_dev[i + 1], sizeof(dev_rec_t) * (size_t)(s_ndev - i - 1));
    memmove(&s_last[i], &s_last[i + 1], sizeof(uint64_t) * (size_t)(s_ndev - i - 1));
    s_ndev--;
}

// Oublie les appareils qui n'ont pas servi depuis 90 jours, comptés sur l'horloge du dernier
// appareil actif (le relais n'a pas d'heure). Jamais un appareil qui vient d'être créé (pas encore de
// compteur), ni celui de la requête en cours (*keep, n° mis à jour ; NULL : aucun). Retourne true si la
// liste a changé.
static bool expire(int *keep)
{
    uint64_t newest = 0;
    for (int i = 0; i < s_ndev; i++)
        if (s_last[i] > newest) newest = s_last[i];
    bool changed = false;
    for (int i = s_ndev - 1; i >= 0; i--)
        if (s_last[i] && s_last[i] + DEV_IDLE_MS < newest && !(keep && i == *keep)) {
            app_event("Appareil %s oublie (90 jours sans servir)", s_dev[i].name);
            remove_dev(i);
            if (keep && i < *keep) (*keep)--;
            changed = true;
        }
    return changed;
}

// Nouvel appareil, clé K = HMAC(H, "TLDEV1" ‖ nonce ‖ id). Le moins récemment servi laisse sa place.
static void new_device(const uint8_t nonce[PA_NONCE_LEN], const char *name, char dev[AUTH_DEV_HEX + 1])
{
    expire(NULL);
    if (s_ndev == AUTH_MAX_DEV) {
        int old = 0;
        for (int i = 1; i < s_ndev; i++)
            if (s_last[i] < s_last[old]) old = i;
        remove_dev(old);
    }
    dev_rec_t *d = &s_dev[s_ndev];
    memset(d, 0, sizeof *d);
    esp_fill_random(d->id, PA_DEV_LEN);
    pa_dev_key(s_hash, nonce, d->id, d->k);
    int k = 0;
    for (const char *p = name ? name : ""; *p && k < (int)sizeof d->name - 1; p++)
        if (*p >= 0x20 && *p < 0x7F && *p != '"' && *p != '\\') d->name[k++] = *p;
    if (!k) strcpy(d->name, "appareil");
    s_last[s_ndev] = 0;   // le premier compteur de la page (son horloge) sera accepté
    s_ndev++;
    to_hex(d->id, PA_DEV_LEN, dev);
    save();
}

// Retrouve un défi encore valable et le consomme (usage unique, réussite ou non).
static bool take_challenge(const char *nonce_hex, uint8_t nonce[PA_NONCE_LEN], uint8_t nsalt[PA_SALT_LEN])
{
    if (!pa_from_hex(nonce_hex, nonce, PA_NONCE_LEN)) return false;
    uint32_t now = app_now_ms();
    for (int i = 0; i < MAX_CHAL; i++) {
        if (!s_ch[i].live || !tl_ct_equal(s_ch[i].nonce, nonce, PA_NONCE_LEN)) continue;
        s_ch[i].live = false;
        if (now - s_ch[i].t > CHAL_MS) return false;
        memcpy(nsalt, s_ch[i].nsalt, PA_SALT_LEN);
        return true;
    }
    return false;
}

static bool locked(uint32_t *wait_s)
{
    uint32_t now = app_now_ms();
    if (!s_locked_until) return false;   // 0 : pas d'attente (la différence signée se retourne après 25 jours)
    if ((int32_t)(s_locked_until - now) <= 0) {
        s_locked_until = 0;
        return false;
    }
    if (wait_s) *wait_s = (s_locked_until - now) / 1000 + 1;
    return true;
}

static void failed(void)
{
    if (++s_fails >= 5) {
        // 5 essais, puis 1 min d'attente, doublée à chaque nouvel échec (15 min au plus).
        uint32_t wait = 60000u << (s_fails - 5 < 4 ? s_fails - 5 : 4);
        if (wait > 900000) wait = 900000;
        s_locked_until = app_now_ms() + wait;
        if (!s_locked_until) s_locked_until = 1;
    }
}

bool auth_has_code(void)
{
    lock();
    bool h = s_has;
    unlock();
    return h;
}

size_t auth_challenge_json(char *out, size_t n)
{
    lock();
    int i = s_ch_next;
    s_ch_next = (s_ch_next + 1) % MAX_CHAL;   // le plus ancien défi est remplacé
    esp_fill_random(s_ch[i].nonce, PA_NONCE_LEN);
    esp_fill_random(s_ch[i].nsalt, PA_SALT_LEN);
    s_ch[i].t = app_now_ms();
    s_ch[i].live = true;
    char nonce[2 * PA_NONCE_LEN + 1], nsalt[2 * PA_SALT_LEN + 1], salt[2 * PA_SALT_LEN + 1];
    to_hex(s_ch[i].nonce, PA_NONCE_LEN, nonce);
    to_hex(s_ch[i].nsalt, PA_SALT_LEN, nsalt);
    to_hex(s_salt, PA_SALT_LEN, salt);
    bool has = s_has;
    unlock();
    int k = snprintf(out, n, "{\"code\":%d,\"iter\":%d,\"nonce\":\"%s\",\"nsalt\":\"%s\"", has, PA_ITER, nonce, nsalt);
    if (has) k += snprintf(out + k, n - (size_t)k, ",\"salt\":\"%s\"", salt);
    k += snprintf(out + k, n - (size_t)k, "}");
    return (size_t)k;
}

int auth_login(const char *nonce_hex, const char *resp_hex, const char *name, char dev[AUTH_DEV_HEX + 1],
               uint32_t *wait_s)
{
    lock();
    if (locked(wait_s)) {
        unlock();
        return -2;
    }
    uint8_t nonce[PA_NONCE_LEN], nsalt[PA_SALT_LEN], resp[PA_KEY_LEN], want[PA_KEY_LEN];
    bool ok = false;
    // Défi inconnu ou périmé (page ouverte trop longtemps, ou défis demandés en masse) : aucun code n'a été
    // essayé, donc rien n'est compté.
    if (!s_has || !take_challenge(nonce_hex, nonce, nsalt)) {
        unlock();
        return -3;
    }
    if (pa_from_hex(resp_hex, resp, PA_KEY_LEN)) {
        pa_login_resp(s_hash, nonce, want);
        ok = tl_ct_equal(want, resp, PA_KEY_LEN);
    }
    if (ok) {
        s_fails = 0;
        new_device(nonce, name, dev);
    } else {
        failed();
    }
    int fails = s_fails;
    unlock();
    if (ok) app_event("Code accepte (nouvel appareil autorise : %.23s)", name && *name ? name : "appareil");
    else app_event("Code refuse (%d essai%s)", fails, fails > 1 ? "s" : "");
    return ok ? 0 : -1;
}

const char *auth_set_code(const char *nonce_hex, const char *hn_hex, const char *enc_hex, const char *mac_hex,
                          const char *name, char dev[AUTH_DEV_HEX + 1])
{
    uint8_t nonce[PA_NONCE_LEN], nsalt[PA_SALT_LEN], hn[PA_KEY_LEN], enc[PA_KEY_LEN], mac[PA_KEY_LEN];
    lock();
    if (locked(NULL)) {
        unlock();
        return "trop d'essais : attendre";
    }
    if (!take_challenge(nonce_hex, nonce, nsalt)) {
        unlock();
        return "defi perime : recommencer";
    }
    if (s_has) {
        if (!pa_from_hex(enc_hex, enc, PA_KEY_LEN) || !pa_from_hex(mac_hex, mac, PA_KEY_LEN) ||
            !pa_change_open(s_hash, nonce, enc, mac, hn)) {
            failed();
            unlock();
            app_event("Changement de code refuse (ancien code faux)");
            return "ancien code faux";
        }
    } else if (!pa_from_hex(hn_hex, hn, PA_KEY_LEN)) {
        unlock();
        return "requete invalide";
    }
    // La longueur du code (8 à 32 caractères ; un code plus court choisi avant reste valable) est
    // vérifiée par la page : le relais ne le voit pas.
    memcpy(s_salt, nsalt, PA_SALT_LEN);
    memcpy(s_hash, hn, PA_KEY_LEN);
    s_has = true;
    s_fails = 0;
    s_ndev = 0;   // tous les appareils devront saisir le nouveau code
    new_device(nonce, name, dev);   // enregistre aussi le code
    unlock();
    app_event("Code d'acces change (autres appareils deconnectes)");
    return NULL;
}

int auth_check(const char *method, const char *uri, const char *dev, const char *ctr, const char *body_hex,
               const char *mac_hex, uint64_t *last)
{
    uint8_t mac[PA_KEY_LEN], want[PA_KEY_LEN];
    uint64_t c;
    s_req_ok = false;
    if (!pa_parse_ctr(ctr, &c) || !mac_hex || !pa_from_hex(mac_hex, mac, PA_KEY_LEN) || !body_hex) return -1;
    lock();
    int i = find_dev(dev);
    int rc = -1;
    if (i >= 0 && pa_req_mac(s_dev[i].k, method, uri, ctr, body_hex, want) && tl_ct_equal(want, mac, PA_KEY_LEN)) {
        if (c <= s_last[i]) {
            *last = s_last[i];
            rc = -2;
        } else {
            rc = 0;
            s_last[i] = c;
            memcpy(s_req_k, s_dev[i].k, PA_KEY_LEN);
            snprintf(s_req_ctr, sizeof s_req_ctr, "%s", ctr);
            s_req_ok = true;
            bool changed = expire(&i);
            uint64_t old[AUTH_MAX_DEV];
            for (int j = 0; j < s_ndev; j++) old[j] = s_dev[j].saved;
            if (!s_dev[i].saved || c > s_dev[i].saved + CTR_SAVE_MS) {   // 0 : jamais servi, donc 1er compteur toujours écrit
                // Écrit avant d'exécuter : après un redémarrage, cette requête reste refusée.
                for (int j = 0; j < s_ndev; j++) s_dev[j].saved = s_last[j];
                changed = true;
            }
            // Flash en panne : la commande passe (sinon le boîtier ne serait plus commandable), et le compteur
            // sera réécrit à la commande suivante.
            if (changed && !save()) {
                for (int j = 0; j < s_ndev; j++) s_dev[j].saved = old[j];
                static bool logged;
                if (!logged) app_event("Compteur des appareils non enregistre (memoire flash)");
                logged = true;
            }
        }
    }
    unlock();
    return rc;
}

void auth_req_reset(void) { s_req_ok = false; }

bool auth_req_decrypt(const char *field, const char *hex, char *out, size_t n)
{
    size_t l = hex ? strlen(hex) : 0;
    if (!s_req_ok || l % 2 || l / 2 >= n) return false;
    if (!pa_from_hex(hex, (uint8_t *)out, (int)(l / 2))) return false;
    pa_xor(s_req_k, s_req_ctr, field, (uint8_t *)out, (int)(l / 2));
    out[l / 2] = 0;
    return strlen(out) == l / 2;   // pas de zéro au milieu
}

bool auth_device_known(const char *dev)
{
    lock();
    bool ok = find_dev(dev) >= 0;
    unlock();
    return ok;
}

size_t auth_devices_json(char *out, size_t n, const char *me)
{
    lock();
    int mi = find_dev(me);
    size_t k = (size_t)snprintf(out, n, "[");
    for (int i = 0; i < s_ndev && k < n; i++) {
        char id[AUTH_DEV_HEX + 1];
        to_hex(s_dev[i].id, PA_DEV_LEN, id);
        k += (size_t)snprintf(out + k, n - k, "%s{\"id\":\"%s\",\"name\":\"%s\",\"last\":%llu,\"me\":%d}", i ? "," : "",
                              id, s_dev[i].name, (unsigned long long)s_last[i], i == mi);
    }
    if (k < n) k += (size_t)snprintf(out + k, n - k, "]");
    unlock();
    return k;
}

bool auth_forget(const char *dev)
{
    lock();
    int i = find_dev(dev);
    char name[24] = "";
    if (i >= 0) {
        snprintf(name, sizeof name, "%s", s_dev[i].name);
        remove_dev(i);
        save();
    }
    unlock();
    if (i >= 0) app_event("Appareil %s oublie", name);
    return i >= 0;
}

// Sauvegarde de la configuration : sel et clé H en hexadécimal (32 + 64 caractères). Faux sans code.
bool auth_export(char salt_hex[2 * PA_SALT_LEN + 1], char hash_hex[2 * PA_KEY_LEN + 1])
{
    lock();
    bool ok = s_has;
    if (ok) {
        to_hex(s_salt, PA_SALT_LEN, salt_hex);
        to_hex(s_hash, PA_KEY_LEN, hash_hex);
    }
    unlock();
    return ok;
}

// Restauration : remet le code d'une sauvegarde (sel et H). Tous les appareils devront se reconnecter.
bool auth_restore(const char *salt_hex, const char *hash_hex)
{
    uint8_t s[PA_SALT_LEN], h[PA_KEY_LEN];
    if (!pa_from_hex(salt_hex, s, PA_SALT_LEN) || !pa_from_hex(hash_hex, h, PA_KEY_LEN)) return false;
    lock();
    memcpy(s_salt, s, PA_SALT_LEN);
    memcpy(s_hash, h, PA_KEY_LEN);
    s_has = true;
    s_fails = 0;
    s_ndev = 0;
    save();
    unlock();
    app_event("Code d'acces restaure (sauvegarde) : appareils deconnectes");
    return true;
}

// Champ secret d'une réponse, chiffré pour l'appareil de la requête en cours (même flot que
// auth_req_decrypt) : hexadécimal dans out. Faux sans requête signée.
bool auth_req_encrypt(const char *field, const char *plain, char *out, size_t n)
{
    size_t l = strlen(plain);
    if (!s_req_ok || 2 * l + 1 > n || l > 128) return false;
    uint8_t b[128];
    memcpy(b, plain, l);
    pa_xor(s_req_k, s_req_ctr, field, b, (int)l);
    to_hex(b, (int)l, out);
    out[2 * l] = 0;
    return true;
}

const char *auth_req_ctr(void) { return s_req_ok ? s_req_ctr : ""; }

void auth_reset(void)
{
    lock();
    s_has = false;
    s_ndev = 0;
    s_fails = 0;
    s_locked_until = 0;
    save();
    unlock();
    app_event("Code d'acces efface (console)");
}
