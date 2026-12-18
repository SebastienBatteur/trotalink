#include "uartlink.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "fwsign.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "uart";

#define UART_PORT UART_NUM_1
#define PIN_TX 1   // GPIO1 : broche « 1 », côté 5V/GND (TX/RX croisés entre les cartes)
#define PIN_RX 0   // GPIO0 : broche « 0 »
#define RX_IDLE_ABORT_MS 15000

static uartlink_cb_t s_cb;
static SemaphoreHandle_t s_tx;
static QueueHandle_t s_ack_q;
static uint8_t *s_msg_buf;
static size_t s_msg_cap;
static volatile bool s_sending;

typedef struct {
    uint8_t status;
    uint32_t offset;
    char why[UARTLINK_WHY_MAX];   // raison d'un refus, envoyée après le statut (vide sur une ancienne carte)
} ack_t;

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void wr32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void send_locked(uint8_t type, const void *p, size_t n)
{
    uint8_t f[LINK_MAX_FRAME];
    size_t len = link_encode(type, (const uint8_t *)p, n, f, sizeof f);
    if (len) uart_write_bytes(UART_PORT, f, len);
}

void uartlink_send(uint8_t type, const void *p, size_t n)
{
    if (!s_tx) return;   // pas encore démarré (événement du journal au démarrage)
    xSemaphoreTake(s_tx, portMAX_DELAY);
    send_locked(type, p, n);
    xSemaphoreGive(s_tx);
}

void uartlink_send_msg(uint8_t kind, uint8_t id, const void *d, size_t n)
{
    if (!s_tx) return;   // pas encore démarré
    const uint8_t *b = (const uint8_t *)d;
    uint8_t p[LINK_MAX_PAYLOAD];
    size_t off = 0;
    uint8_t seq = 0;
    xSemaphoreTake(s_tx, portMAX_DELAY);
    do {
        size_t c = n - off > LINK_MSG_DATA ? LINK_MSG_DATA : n - off;
        p[0] = kind;
        p[1] = id;
        p[2] = seq++;
        p[3] = off + c >= n ? 1 : 0;
        if (c) memcpy(p + LINK_MSG_HDR, b + off, c);
        send_locked(LINK_MSG, p, LINK_MSG_HDR + c);
        off += c;
    } while (off < n);
    xSemaphoreGive(s_tx);
}

// ---------- réception d'une image (cette carte est mise à jour) ----------

static esp_ota_handle_t s_ota;
static const esp_partition_t *s_ota_part;
static uint32_t s_ota_off, s_ota_last_ms;
static volatile bool s_ota_on;

static portMUX_TYPE s_claim_mux = portMUX_INITIALIZER_UNLOCKED;
static bool s_claimed;

bool uartlink_ota_claim(void)
{
    taskENTER_CRITICAL(&s_claim_mux);
    bool ok = !s_claimed;
    s_claimed = true;
    taskEXIT_CRITICAL(&s_claim_mux);
    return ok;
}

void uartlink_ota_unclaim(void)
{
    taskENTER_CRITICAL(&s_claim_mux);
    s_claimed = false;
    taskEXIT_CRITICAL(&s_claim_mux);
}

// Réception terminée sans redémarrage (échec, refus, abandon).
static void ota_rx_end(void)
{
    s_ota_on = false;
    uartlink_ota_unclaim();
}

bool uartlink_ota_receiving(void) { return s_ota_on; }
bool uartlink_ota_sending(void) { return s_sending; }

// Accusé : statut u8, offset u32, puis (refus) la raison en texte, sans 0 final. Une ancienne carte
// ne lit que les 5 premiers octets.
static void ack_why(uint8_t status, uint32_t off, const char *why)
{
    uint8_t p[5 + UARTLINK_WHY_MAX] = {status};
    wr32(p + 1, off);
    size_t n = why ? strnlen(why, UARTLINK_WHY_MAX - 1) : 0;
    if (n) memcpy(p + 5, why, n);
    uartlink_send(LINK_OTA_ACK, p, 5 + n);
}

static void ack(uint8_t status, uint32_t off) { ack_why(status, off, NULL); }

// Statuts : 0 OK, 1 début impossible, 2 pas de mise à jour en cours, 3 écriture, 4 décalage,
// 5 image refusée, 6 mise à jour refusée maintenant (bande en marche…).
static void ota_frame(const link_parser_t *p)
{
    s_ota_last_ms = now_ms();
    switch (p->type) {
    case LINK_OTA_BEGIN: {
        if (p->len < 4) break;
        if (s_ota_on) {
            esp_ota_abort(s_ota);
            ota_rx_end();
        }
        const char *busy = s_cb.ota_allow ? s_cb.ota_allow() : NULL;
        if (!busy && !uartlink_ota_claim()) busy = "une mise a jour est deja en cours";
        if (busy) {
            ack_why(6, 0, busy);
            break;
        }
        s_ota_part = esp_ota_get_next_update_partition(NULL);
        uint32_t size = rd32(p->buf);
        ESP_LOGI(TAG, "mise a jour recue : %lu octets", (unsigned long)size);
        esp_err_t be = s_ota_part ? esp_ota_begin(s_ota_part, size, &s_ota) : ESP_ERR_NOT_FOUND;
        if (be != ESP_OK) {
            uartlink_ota_unclaim();
            ack_why(1, 0, esp_err_to_name(be));
            break;
        }
        s_ota_on = true;
        s_ota_off = 0;
        ack(0, 0);
        break;
    }
    case LINK_OTA_DATA: {
        if (!s_ota_on || p->len < 5) {
            ack(2, s_ota_off);
            break;
        }
        uint32_t off = rd32(p->buf), n = p->len - 4u;
        if (off == s_ota_off) {
            esp_err_t we = esp_ota_write(s_ota, p->buf + 4, n);
            if (we != ESP_OK) {
                ack_why(3, s_ota_off, esp_err_to_name(we));
                break;
            }
            s_ota_off += n;
            ack(0, s_ota_off);
        } else if (off + n == s_ota_off) {
            ack(0, s_ota_off);   // morceau déjà écrit (accusé perdu)
        } else {
            ack(4, s_ota_off);
        }
        break;
    }
    case LINK_OTA_END:
        if (!s_ota_on) {
            ack(2, 0);
            break;
        }
        // La bande a pu être lancée à la console depuis le début : pas de redémarrage maintenant.
        const char *late = s_cb.ota_allow ? s_cb.ota_allow() : NULL;
        if (late) {
            esp_ota_abort(s_ota);
            ota_rx_end();
            ack_why(6, s_ota_off, late);
            break;
        }
        esp_err_t e = esp_ota_end(s_ota);   // s_ota_on reste vrai pendant la vérification et jusqu'au redémarrage
        const char *why = e != ESP_OK ? esp_err_to_name(e) : fws_check_partition(s_ota_part, s_ota_off);   // signature, version
        if (!why && esp_ota_set_boot_partition(s_ota_part) != ESP_OK) why = "partition de demarrage";
        if (why) {
            ota_rx_end();
            ESP_LOGW(TAG, "image refusee : %s", why);
            ack_why(5, s_ota_off, why);
            break;
        }
        ack(0, s_ota_off);
        ESP_LOGI(TAG, "mise a jour terminee, redemarrage");
        vTaskDelay(pdMS_TO_TICKS(300));
        esp_restart();
        break;
    default:
        break;
    }
}

// ---------- tâche de réception ----------

static void rx_task(void *arg)
{
    static link_parser_t p;
    static link_msg_rx_t m;
    link_parser_init(&p);
    link_msg_init(&m, s_msg_buf, s_msg_cap);
    uint8_t b[256];
    for (;;) {
        int n = uart_read_bytes(UART_PORT, b, sizeof b, pdMS_TO_TICKS(20));
        for (int i = 0; i < n; i++) {
            if (!link_parser_feed(&p, b[i])) continue;
            if (p.type == LINK_MSG) {
                if (link_msg_feed(&m, p.buf, p.len) && s_cb.on_msg) s_cb.on_msg(m.kind, m.id, m.buf, m.len);
            } else if (p.type == LINK_OTA_ACK) {
                if (p.len >= 5) {
                    ack_t a = {.status = p.buf[0], .offset = rd32(p.buf + 1)};
                    size_t w = p.len - 5u < UARTLINK_WHY_MAX - 1 ? p.len - 5u : UARTLINK_WHY_MAX - 1;
                    memcpy(a.why, p.buf + 5, w);
                    a.why[w] = 0;
                    xQueueSend(s_ack_q, &a, 0);
                }
            } else if (p.type >= LINK_OTA_BEGIN && p.type <= LINK_OTA_END) {
                ota_frame(&p);
            } else if (s_cb.on_frame) {
                s_cb.on_frame(&p);
            }
        }
        uint32_t now = now_ms();
        if (s_ota_on && now - s_ota_last_ms > RX_IDLE_ABORT_MS) {
            // L'autre carte a abandonné : on ne reste pas bloqué en mise à jour.
            esp_ota_abort(s_ota);
            ota_rx_end();
            ESP_LOGW(TAG, "mise a jour abandonnee (plus de donnees depuis 15 s)");
        }
        if (s_cb.tick) s_cb.tick(now);
    }
}

void uartlink_start(const uartlink_cb_t *cb, size_t msg_cap)
{
    s_cb = *cb;
    s_msg_cap = msg_cap;
    s_msg_buf = malloc(msg_cap + 1);
    s_tx = xSemaphoreCreateMutex();
    s_ack_q = xQueueCreate(4, sizeof(ack_t));
    uart_config_t c = {
        .baud_rate = LINK_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(UART_PORT, 4096, 4096, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(UART_PORT, &c));
    ESP_ERROR_CHECK(uart_set_pin(UART_PORT, PIN_TX, PIN_RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    xTaskCreate(rx_task, "uartlink", 8192, NULL, 5, NULL);   // vérification RSA d'une image reçue
}

// ---------- envoi d'une image à l'autre carte ----------

static uint32_t s_out_off;
static uint8_t s_last_status;
static char s_last_why[UARTLINK_WHY_MAX];
static bool s_last_answered;   // l'autre carte a répondu au moins une fois depuis le début

const char *uartlink_ota_error(void)
{
    static char e[UARTLINK_WHY_MAX + 48];
    if (!s_last_answered) return "pas de reponse";
    if (s_last_status == 0) return "pas d'accuse dans le delai";
    static const char *const names[] = {"", "debut impossible", "pas de mise a jour en cours", "ecriture flash",
                                        "decalage", "image refusee", "refusee maintenant (bande en marche ?)"};
    const char *n = s_last_status < sizeof names / sizeof names[0] ? names[s_last_status] : "erreur";
    if (s_last_why[0]) snprintf(e, sizeof e, "%s : %s", n, s_last_why);
    else snprintf(e, sizeof e, "%s (code %u)", n, s_last_status);
    return e;
}

static bool wait_ack(uint32_t offset, int timeout_ms)
{
    ack_t a;
    TickType_t until = xTaskGetTickCount() + pdMS_TO_TICKS(timeout_ms);
    for (;;) {
        int32_t left = (int32_t)(until - xTaskGetTickCount());
        if (left <= 0 || xQueueReceive(s_ack_q, &a, (TickType_t)left) != pdTRUE) return false;
        s_last_answered = true;
        s_last_status = a.status;
        if (a.status != 0) {
            memcpy(s_last_why, a.why, sizeof s_last_why);
            ESP_LOGW(TAG, "erreur de mise a jour %u a %lu : %s", a.status, (unsigned long)a.offset, a.why);
            return false;
        }
        if (a.offset == offset) return true;
    }
}

bool uartlink_ota_begin(uint32_t size)
{
    xQueueReset(s_ack_q);
    s_sending = true;
    s_out_off = 0;
    s_last_status = 0;
    s_last_why[0] = 0;
    s_last_answered = false;
    uint8_t p[4];
    wr32(p, size);
    uartlink_send(LINK_OTA_BEGIN, p, 4);
    if (!wait_ack(0, 20000)) {   // l'effacement de la partition prend quelques secondes
        s_sending = false;
        return false;
    }
    return true;
}

bool uartlink_ota_write(const uint8_t *d, size_t len)
{
    while (len > 0) {
        size_t n = len > LINK_OTA_CHUNK ? LINK_OTA_CHUNK : len;
        uint8_t p[4 + LINK_OTA_CHUNK];
        wr32(p, s_out_off);
        memcpy(p + 4, d, n);
        bool ok = false;
        for (int tries = 0; tries < 3 && !ok; tries++) {
            uartlink_send(LINK_OTA_DATA, p, 4 + n);
            ok = wait_ack(s_out_off + (uint32_t)n, 2000);
            if (!ok && s_last_status != 0) break;   // refus explicite : inutile de renvoyer
        }
        if (!ok) {
            s_sending = false;
            return false;
        }
        s_out_off += (uint32_t)n;
        d += n;
        len -= n;
    }
    return true;
}

bool uartlink_ota_end(void)
{
    uartlink_send(LINK_OTA_END, NULL, 0);
    bool ok = wait_ack(s_out_off, 10000);
    s_sending = false;
    return ok;
}

void uartlink_ota_abort(void) { s_sending = false; }
