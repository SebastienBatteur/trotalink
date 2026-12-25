// Commandes sur le port série (USB intégré), pour les essais depuis le PC.
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "ble.h"
#include "console.h"
#include "control.h"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_app_desc.h"
#include "esp_image_format.h"
#include "remote.h"
#include "uartlink.h"

static uint16_t parse_kmh(const char *s)
{
    float v = strtof(s, NULL);
    if (v <= 0 || v > 30) return 0;
    return (uint16_t)(v * 100.0f + 0.5f);
}

static void print_state(void)
{
    app_lock();
    app_t *a = &g_app;
    printf("ETAT tapis %s%s, consigne tapis %u.%02u, bande %u.%02u km/h, max %u.%02u, mode %d, %s (%s)\n",
           a->tm_connected ? "connecte" : "absent", a->tm_ready ? " pret" : "", a->tm_speed_cs / 100,
           a->tm_speed_cs % 100, fp_speed_cs(&a->fp) / 100, fp_speed_cs(&a->fp) % 100,
           safety_effective_max(&a->safety) / 100, safety_effective_max(&a->safety) % 100, a->mode,
           a->safety.suspended ? "commande suspendue" : "commande active", safety_reason_name(a->safety.reason));
    if (a->tm_connected && a->tm_rssi)
        printf("ETAT signal du tapis %d dBm (pire %d dBm depuis la connexion)\n", a->tm_rssi, a->tm_rssi_min);
    printf("ETAT montre %s, FC %u%s, relais %s (%lu etapes), suivi : %s, seance : %s\n",
           a->watch_connected ? "connectee" : "absente", a->hr_bpm, a->hr_subscribed ? " (abonne)" : "",
           a->relay_present ? "present" : "absent", (unsigned long)a->step_msgs, wf_state_name(a->wf.state),
           runner_state_name(a->runner.state));
    app_unlock();
}

static void help(void)
{
    printf("Commandes : etat | stop | armer | demarrer | vitesse <km/h> | limite <km/h> | reprendre |\n"
           "            suivre | nonsuivre | seance <paliers separes par ;> | coupe (test liaison tapis) |\n"
           "            usine (efface reglages, codes, Wi-Fi et appairages des deux cartes)\n");
}

// ---- Mise à jour du relais depuis le PC, par la carte principale (développement) ----
// Protocole ligne par ligne (outil : tools/flash_relais.py) :
//   rota_debut <taille>   -> "ROTA OK 0"
//   rota_data <hex>       -> "ROTA OK <octets transmis>"  (au plus 192 octets par ligne)
//   rota_fin              -> "ROTA OK <taille>"            (le relais redémarre)
//   rota_annule
// Toute erreur : "ROTA ERREUR <raison>" et la mise à jour est abandonnée.
// Vérifie le nom de projet dans l'en-tête de l'image (évite d'envoyer le mauvais firmware).
static bool image_is(const uint8_t *buf, int len, const char *project)
{
    size_t off = sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t);
    if (len < (int)(off + offsetof(esp_app_desc_t, project_name) + sizeof(((esp_app_desc_t *)0)->project_name)))
        return false;
    uint32_t magic;   // lecture champ par champ : le tampon ne contient pas tout l'en-tête
    memcpy(&magic, buf + off + offsetof(esp_app_desc_t, magic_word), sizeof magic);
    const char *name = (const char *)buf + off + offsetof(esp_app_desc_t, project_name);
    return magic == ESP_APP_DESC_MAGIC_WORD && strncmp(name, project, sizeof(((esp_app_desc_t *)0)->project_name)) == 0;
}

static bool s_rota;
static uint32_t s_rota_size, s_rota_done, s_rota_last_ms;
static SemaphoreHandle_t s_rota_lock;   // tenu pendant toute une commande rota_
#define ROTA_SILENT_MS 15000           // comme l'abandon côté relais (uartlink)

static void rota_fail(const char *why)
{
    if (s_rota) uartlink_ota_abort();
    s_rota = false;
    app_lock();
    g_app.ota_busy = false;
    app_unlock();
    printf("ROTA ERREUR %s\n", why);
    app_event_long("Mise a jour du relais (PC) echouee :", why);
}
// Échec côté relais : sa raison (signature, version, mise à jour en cours…), ou « pas de reponse ».
static void rota_fail_ota(const char *what)
{
    char e[160];
    snprintf(e, sizeof e, "%s : %s", what, uartlink_ota_error());
    rota_fail(e);
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static void rota_cmd(char *line)
{
    if (!strncmp(line, "rota_debut ", 11)) {
        uint32_t size = (uint32_t)strtoul(line + 11, NULL, 10);
        if (size < 1024 || size > 0x1E0000) {   // avant de couper quoi que ce soit
            printf("ROTA ERREUR taille invalide\n");
            return;
        }
        char why[48];
        if (!control_update_begin(why, sizeof why)) {
            printf("ROTA ERREUR %s\n", why);
            return;
        }
        s_rota_size = size;
        app_lock();
        g_app.ota_busy = true;
        app_unlock();
        app_event("Mise a jour du relais depuis le PC (%lu octets)", (unsigned long)s_rota_size);
        s_rota_done = 0;
        s_rota = true;
        if (!uartlink_ota_begin(s_rota_size)) {
            rota_fail_ota("le relais refuse la mise a jour");
            return;
        }
        printf("ROTA OK 0\n");
    } else if (!strncmp(line, "rota_data ", 10)) {
        if (!s_rota) {
            printf("ROTA ERREUR pas de mise a jour en cours\n");
            return;
        }
        static uint8_t buf[192];
        const char *h = line + 10;
        size_t n = 0;
        while (h[0] && h[1] && n < sizeof buf) {
            int a = hexval(h[0]), b = hexval(h[1]);
            if (a < 0 || b < 0) break;
            buf[n++] = (uint8_t)(a << 4 | b);
            h += 2;
        }
        if (*h || n == 0) {
            rota_fail("ligne hexa invalide");
            return;
        }
        if (s_rota_done == 0 && !image_is(buf, (int)n, "trotalink_relay")) {
            rota_fail("ce fichier n'est pas le firmware du relais");
            return;
        }
        if (s_rota_done + n > s_rota_size) {
            rota_fail("plus de donnees que la taille annoncee");
            return;
        }
        if (!uartlink_ota_write(buf, n)) {
            rota_fail_ota("transfert vers le relais interrompu");
            return;
        }
        s_rota_done += (uint32_t)n;
        printf("ROTA OK %lu\n", (unsigned long)s_rota_done);
    } else if (!strcmp(line, "rota_fin")) {
        if (!s_rota || s_rota_done != s_rota_size) {
            rota_fail("image incomplete");
            return;
        }
        if (!uartlink_ota_end()) {
            rota_fail_ota("le relais refuse l'image");
            return;
        }
        s_rota = false;
        app_lock();
        g_app.ota_busy = false;
        app_unlock();
        app_event("Relais mis a jour depuis le PC, il redemarre");
        printf("ROTA OK %lu\n", (unsigned long)s_rota_done);
    } else if (!strcmp(line, "rota_annule")) {
        rota_fail("annulee");
    }
}

// Appelé par la tâche de l'UART, qui reçoit aussi les accusés attendus par rota_cmd : ne jamais l'y faire attendre.
void console_tick(uint32_t now)
{
    if (!s_rota_lock || xSemaphoreTake(s_rota_lock, 0) != pdTRUE) return;
    if (s_rota && (int32_t)(now - s_rota_last_ms) > ROTA_SILENT_MS) rota_fail("le PC n'envoie plus rien");
    xSemaphoreGive(s_rota_lock);
}

static void handle(char *line)
{
    char *nl = strpbrk(line, "\r\n");
    if (nl) *nl = 0;
    if (!*line) return;
    if (!strncmp(line, "rota_", 5)) {
        xSemaphoreTake(s_rota_lock, portMAX_DELAY);
        rota_cmd(line);
        s_rota_last_ms = app_now_ms();
        xSemaphoreGive(s_rota_lock);
        return;
    }
    if (control_updating() && strcmp(line, "etat") && strcmp(line, "stop") && strcmp(line, "journal")) {
        printf("ERREUR mise a jour en cours\n");
        return;
    }
    if (!strcmp(line, "etat")) print_state();
    else if (!strcmp(line, "code_efface") || !strcmp(line, "wifi_oublie") || !strcmp(line, "wifi")) {
        // Wi-Fi et code d'accès sont gérés par le relais.
        char r[256];
        if (remote_relay_cmd(line, r, sizeof r)) printf("RELAIS %s\n", r);
        else printf("RELAIS sans reponse\n");
    }
    else if (!strcmp(line, "usine")) {
        // Remise à zéro complète des deux cartes (accès physique) : relais d'abord, puis cette carte.
        char why[64] = "";
        if (!control_can_update(why, sizeof why)) {
            printf("ERREUR %s\n", why);
            return;
        }
        char r[256];
        if (remote_relay_cmd("usine", r, sizeof r)) printf("RELAIS %s\n", r);
        else printf("RELAIS sans reponse : seule la carte principale est remise a zero\n");
        bool ok = control_factory_reset("console serie", why, sizeof why);
        printf("%s %s\n", ok ? "OK" : "ERREUR", why);
    }
    else if (!strcmp(line, "journal")) {
        static char j[40 * 110 + 16];
        app_log_json(j, sizeof j);
        printf("JOURNAL %s\n", j);
    }
    else if (!strcmp(line, "stop")) control_stop("console serie");
    else if (!strcmp(line, "armer") || !strcmp(line, "controle")) control_manual_arm();
    else if (!strcmp(line, "demarrer")) control_manual_start();
    else if (!strncmp(line, "vitesse ", 8)) control_manual_speed(parse_kmh(line + 8));
    else if (!strncmp(line, "limite ", 7)) {
        uint16_t v = parse_kmh(line + 7);
        if (v >= 100) {
            app_lock();
            settings_t s = g_app.settings;
            app_unlock();
            s.user_limit_cs = v;
            control_set_settings(&s);
        }
    } else if (!strcmp(line, "reprendre")) control_resume();
    else if (!strcmp(line, "suivre")) control_follow(true);
    else if (!strcmp(line, "nonsuivre")) control_follow(false);
    else if (!strncmp(line, "seance ", 7)) {
        char err[80];
        if (!control_start_workout(line + 7, err, sizeof err)) printf("ERREUR %s\n", err);
    } else if (!strcmp(line, "coupe")) tm_force_disconnect();
    else help();
}

static void task(void *arg)
{
    static char line[512];   // rota_data : 192 octets en hexa
    for (;;) {
        if (fgets(line, sizeof line, stdin)) handle(line);
        else vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void console_start(void)
{
    s_rota_lock = xSemaphoreCreateMutex();
    usb_serial_jtag_driver_config_t c = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    c.rx_buffer_size = 1024;
    if (usb_serial_jtag_driver_install(&c) == ESP_OK) usb_serial_jtag_vfs_use_driver();
    setvbuf(stdin, NULL, _IONBF, 0);
    xTaskCreate(task, "console", 4096, NULL, 3, NULL);
    help();
}
