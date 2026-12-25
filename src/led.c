// Voyant bleu de la Super Mini (GPIO8, allumé à l'état bas).
//   éteint            : tapis non trouvé
//   1 éclat / s       : tapis connecté
//   allumé fixe       : la carte commande la bande (bande en marche, séance ou suivi actif)
//   clignotement 10 Hz : mise à jour en cours, ou alerte avant une accélération / un départ
#include "app.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led.h"
#include "uartlink.h"

#define LED_GPIO 8

static void task(void *arg)
{
    for (uint32_t n = 0;; n++) {   // pas de 50 ms
        app_lock();
        bool conn = g_app.tm_connected;
        bool driving = g_app.mode != MODE_IDLE && g_app.tm_speed_cs > 0;
        bool fast = g_app.ota_busy || g_app.upd || g_app.warning || uartlink_ota_sending() || uartlink_ota_receiving();
        app_unlock();
        bool on;
        if (fast) on = n & 1;
        else if (driving) on = true;
        else if (conn) on = (n % 20) < 2;
        else on = false;
        gpio_set_level(LED_GPIO, on ? 0 : 1);
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

void led_start(void)
{
    gpio_config_t io = {.pin_bit_mask = 1ULL << LED_GPIO, .mode = GPIO_MODE_OUTPUT};
    gpio_config(&io);
    gpio_set_level(LED_GPIO, 1);
    xTaskCreate(task, "led", 2048, NULL, 1, NULL);
}
