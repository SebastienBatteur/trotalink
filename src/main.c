// Trotalink — carte principale : tapis FTMS, footpod, FC, page web, relais.
#include "app.h"
#include "ble.h"
#include "console.h"
#include "control.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led.h"
#include "nvs_flash.h"
#include "relay_link.h"

void app_main(void)
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        e = nvs_flash_init();
    }
    ESP_ERROR_CHECK(e);
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    control_init();
    static const char *const reasons[] = {"inconnue", "mise sous tension", "broche EN", "logiciel", "plantage",
                                          "chien de garde int.", "chien de garde tache", "chien de garde",
                                          "sortie de veille", "baisse de tension", "SDIO", "USB", "JTAG",
                                          "erreur eFuse", "alimentation instable", "CPU bloque"};
    esp_reset_reason_t rr = esp_reset_reason();
    app_event("Demarrage (cause : %s)", (unsigned)rr < sizeof reasons / sizeof reasons[0] ? reasons[rr] : "?");
    ESP_LOGI("main", "Trotalink %u.%u, limite %u.%02u km/h, demarrage par la montre : %s", FW_VERSION >> 8,
             FW_VERSION & 0xFF, g_app.settings.user_limit_cs / 100, g_app.settings.user_limit_cs % 100,
             g_app.settings.watch_start ? "oui" : "non");
    ble_start();
    relay_link_start();
    control_start_task();
    console_start();
    led_start();
    vTaskDelay(pdMS_TO_TICKS(5000));
    // Marge pour le TLS (GitHub) : ~48 Ko libres, plus grand bloc ~38 Ko (mesure du 2026-12-14).
    ESP_LOGI("main", "memoire libre %u (min %u, plus grand bloc %u)", (unsigned)esp_get_free_heap_size(),
             (unsigned)esp_get_minimum_free_heap_size(), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
}
