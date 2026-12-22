#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
#include "jlog.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#define LOG_N 40

static SemaphoreHandle_t s_lock;
static struct {
    uint32_t t_ms;
    char text[88];
} s_log[LOG_N];
static uint32_t s_seq;

void app_lock(void)
{
    if (!s_lock) s_lock = xSemaphoreCreateRecursiveMutex();   // premier appel au démarrage (une tâche)
    xSemaphoreTakeRecursive(s_lock, portMAX_DELAY);
}
void app_unlock(void) { xSemaphoreGiveRecursive(s_lock); }
uint32_t app_now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

void app_event_text(const char *b)
{
    ESP_LOGI("evt", "%s", b);
    app_lock();
    s_log[s_seq % LOG_N].t_ms = app_now_ms();
    snprintf(s_log[s_seq % LOG_N].text, sizeof s_log[0].text, "%s", b);
    s_seq++;
    app_unlock();
    jlog_event(b);
}

void app_event(const char *fmt, ...)
{
    char b[96];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    app_event_text(b);
}

// Texte qui peut dépasser une ligne du journal (87 caractères) : motif complet, sur plusieurs lignes.
void app_event_long(const char *title, const char *text)
{
    size_t n = strlen(text);
    if (strlen(title) + 1 + n <= 87) {
        app_event("%s %s", title, text);
        return;
    }
    app_event("%s", title);
    while (n) {
        size_t k = n;
        if (k > 87) {
            for (k = 87; k > 40 && text[k] != ' '; k--) {}
            if (text[k] != ' ') k = 87;
        }
        app_event("%.*s", (int)k, text);
        text += k;
        n -= k;
        while (n && *text == ' ') text++, n--;
    }
}

uint32_t app_event_seq(void) { return s_seq; }

void app_last_event(char *out, size_t n)
{
    app_lock();
    snprintf(out, n, "%s", s_seq ? s_log[(s_seq - 1) % LOG_N].text : "");
    app_unlock();
}

size_t app_log_json(char *out, size_t n)
{
    size_t k = 0;
    app_lock();
    uint32_t end = s_seq, start = end > LOG_N ? end - LOG_N : 0;
    k += (size_t)snprintf(out + k, n - k, "[");
    for (uint32_t i = start; i < end && k < n - 120; i++) {
        const char *s = s_log[i % LOG_N].text;
        k += (size_t)snprintf(out + k, n - k, "%s[%lu,\"", i > start ? "," : "", (unsigned long)s_log[i % LOG_N].t_ms);
        for (; *s && k < n - 8; s++) {
            if (*s == '"' || *s == '\\') out[k++] = '\\';
            out[k++] = (*s >= 0x20 && *s < 0x7f) ? *s : ' ';
        }
        k += (size_t)snprintf(out + k, n - k, "\"]");
    }
    k += (size_t)snprintf(out + k, n - k, "]");
    app_unlock();
    return k;
}
