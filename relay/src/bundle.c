#include "bundle.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "esp_app_desc.h"
#include "esp_image_format.h"
#include "esp_ota_ops.h"
#include "fwsign.h"
#include "mainlink.h"
#include "quiet.h"
#include "uartlink.h"

#define MAX_IMAGE 0x1E0000                 // taille d'une partition ota (partitions.csv)
#define DESC_OFF (sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t))
#define HEAD (DESC_OFF + sizeof(esp_app_desc_t))   // début d'image lu avant de décider

static volatile bool s_busy;
static char s_status[192] = "";

bool bundle_busy(void) { return s_busy; }

bool bundle_reserve(void)
{
    if (!uartlink_ota_claim()) return false;   // autre installation, image reçue par le fil comprise
    app_lock();
    s_busy = true;
    snprintf(s_status, sizeof s_status, "preparation");
    app_unlock();
    return true;
}

void bundle_release(void)
{
    app_lock();
    if (!strcmp(s_status, "preparation")) s_status[0] = 0;   // refusée avant de commencer
    s_busy = false;
    app_unlock();
    uartlink_ota_unclaim();
}

const char *bundle_can_update(void)
{
    char r[160];
    if (!mainlink_call("/api/can_update", "", r, sizeof r, 3000)) return "carte principale injoignable";
    return strstr(r, "\"ok\":true") ? NULL : "refuse : la bande tourne ou une seance est en cours";
}

const char *bundle_prepare(void)
{
    if (quiet_on()) return NULL;
    char r[160];
    if (!mainlink_call("/api/update_begin", "", r, sizeof r, 5000)) return "carte principale injoignable";
    if (!strstr(r, "\"ok\":true")) {
        // Carte principale d'avant la v0.3.3 : elle ne sait pas se taire, seulement dire si c'est permis.
        if (!strstr(r, "action inconnue")) return "refuse : la bande tourne ou une seance est en cours";
        const char *no = bundle_can_update();
        if (no) return no;
    }
    quiet_begin();
    return NULL;
}

void bundle_status(char *out, size_t n)
{
    app_lock();
    snprintf(out, n, "%s", s_status);
    app_unlock();
}

static void status(const char *fmt, const char *what, unsigned pct)
{
    app_lock();
    snprintf(s_status, sizeof s_status, fmt, what, pct);
    app_unlock();
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static bool read_exact(bundle_read_fn rd, void *ctx, uint8_t *b, size_t n)
{
    while (n) {
        int k = rd(ctx, b, (int)n);
        if (k <= 0) return false;
        b += k;
        n -= (size_t)k;
    }
    return true;
}

typedef enum { DEST_RELAY, DEST_MAIN } dest_t;

// Tampon de copie, pris seulement pendant l'installation (4 Ko utiles à la recherche GitHub le reste du temps).
#define PART_BUF 4096
static uint8_t *s_part_buf;

// Échec vers la carte principale : la raison qu'elle a donnée (signature, version, bande en marche…).
static const char *main_err(const char *what)
{
    static char e[160];
    snprintf(e, sizeof e, "%s : %s", what, uartlink_ota_error());
    return e;
}

// Une image du paquet : vérifiée, puis écrite (relais) ou transmise (carte principale), ou
// seulement lue si elle est identique à celle qui tourne. *written : une nouvelle image est prête.
static const char *part(bundle_read_fn rd, void *ctx, dest_t dest, uint32_t size, bool *written,
                        esp_ota_handle_t *h, const esp_partition_t **ph)
{
    uint8_t *const buf = s_part_buf;
    const char *what = dest == DEST_RELAY ? "relais" : "carte principale";
    *written = false;
    if (size < HEAD || size > MAX_IMAGE) return "paquet invalide (taille d'image)";
    if (!read_exact(rd, ctx, buf, HEAD)) return "reception interrompue";
    const esp_app_desc_t *d = (const esp_app_desc_t *)(buf + DESC_OFF);
    const char *project = dest == DEST_RELAY ? "trotalink_relay" : "trotalink_main";
    if (d->magic_word != ESP_APP_DESC_MAGIC_WORD || strncmp(d->project_name, project, sizeof d->project_name))
        return "paquet invalide (images inversees ou abimees)";
    bool same;
    if (dest == DEST_RELAY) {
        same = !memcmp(d->app_elf_sha256, esp_app_get_description()->app_elf_sha256, sizeof d->app_elf_sha256);
    } else {
        uint8_t sha[8];
        same = mainlink_main_image(sha, NULL, 0) && !memcmp(d->app_elf_sha256, sha, 8);
    }
    if (!same) {
        app_event("Mise a jour : %s %s", what, d->version);
        if (dest == DEST_RELAY) {
            *ph = esp_ota_get_next_update_partition(NULL);
            // Effacement au fil de l'écriture : un effacement de 1,6 Mo d'un coup bloquait la réception ~3 s.
            if (!*ph || esp_ota_begin(*ph, OTA_WITH_SEQUENTIAL_WRITES, h) != ESP_OK) return "effacement de la flash du relais impossible";
            if (esp_ota_write(*h, buf, HEAD) != ESP_OK) return "ecriture flash du relais";
        } else {
            status("%s : effacement…", what, 0);
            if (!uartlink_ota_begin(size)) return main_err("la carte principale refuse la mise a jour");
            if (!uartlink_ota_write(buf, HEAD)) return main_err("transfert vers la carte principale interrompu");
        }
    }
    uint32_t done = HEAD;
    unsigned last = 101;
    while (done < size) {
        size_t n = size - done < PART_BUF ? size - done : PART_BUF;
        if (!read_exact(rd, ctx, buf, n)) return "reception interrompue";
        if (!same) {
            if (dest == DEST_RELAY ? esp_ota_write(*h, buf, n) != ESP_OK : !uartlink_ota_write(buf, n))
                return dest == DEST_RELAY ? "ecriture flash du relais" : main_err("transfert vers la carte principale interrompu");
        }
        done += (uint32_t)n;
        unsigned pct = (unsigned)(100ull * done / size);
        if (pct / 5 != last / 5) {
            last = pct;
            status(same ? "%s : deja a jour (%u %%)" : "%s : %u %%", what, pct);
        }
    }
    if (!same) {
        if (dest == DEST_RELAY) {
            esp_err_t e = esp_ota_end(*h);
            *h = 0;   // fermé, même en cas d'échec : pas d'esp_ota_abort ensuite
            if (e != ESP_OK) return "image du relais invalide (abimee)";
            static char why[96];
            const char *w = fws_check_partition(*ph, size);   // signature et version
            if (w) {
                snprintf(why, sizeof why, "image du relais refusee : %s", w);
                return why;
            }
        } else if (!uartlink_ota_end()) {
            return main_err("la carte principale refuse l'image");
        }
        *written = true;
    }
    return NULL;
}

const char *bundle_install(bundle_read_fn rd, void *ctx, bool *restart)
{
    *restart = false;
    const char *err = NULL;
    esp_ota_handle_t h = 0;
    const esp_partition_t *ph = NULL;
    bool relay_new = false, main_new = false;
    uint8_t hdr[BUNDLE_HDR];
    status("%s", "verification", 0);
    if (!read_exact(rd, ctx, hdr, sizeof hdr) || memcmp(hdr, BUNDLE_MAGIC, 8)) {
        err = "ce fichier n'est pas un paquet Trotalink (trotalink-vX.Y.Z.bin)";
    } else {
        err = bundle_prepare();
    }
    if (!err && !(s_part_buf = malloc(PART_BUF))) err = "memoire insuffisante";
    if (!err) err = part(rd, ctx, DEST_RELAY, rd32(hdr + 8), &relay_new, &h, &ph);
    if (!err) err = part(rd, ctx, DEST_MAIN, rd32(hdr + 12), &main_new, &h, &ph);
    free(s_part_buf);
    s_part_buf = NULL;
    if (err) {
        if (h && !relay_new) esp_ota_abort(h);
        if (uartlink_ota_sending()) uartlink_ota_abort();
        status("echec : %s", err, 0);
        app_event_long("Mise a jour echouee :", err);
    } else {
        if (relay_new && esp_ota_set_boot_partition(ph) != ESP_OK) err = "partition de demarrage du relais";
        *restart = relay_new && !err;
        const char *m = err                   ? err
                        : relay_new && main_new ? "les deux cartes sont mises a jour"
                        : relay_new             ? "relais mis a jour (carte principale deja a jour)"
                        : main_new              ? "carte principale mise a jour (relais deja a jour)"
                                                : "deja a jour";
        status("%s", m, 0);
        app_event("Mise a jour : %s", m);
    }
    return err;
}
