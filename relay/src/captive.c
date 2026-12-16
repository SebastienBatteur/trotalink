// Portail captif : sur le point d'accès « Trotalink », toute recherche DNS répond 192.168.4.1.
// Le téléphone teste sa connexion Internet (generate_204, hotspot-detect.html…), reçoit une
// redirection vers la page (web.c) et l'ouvre tout seul, comme le Wi-Fi d'un hôtel.
// Seules les questions venues du point d'accès (192.168.4.x) reçoivent une réponse.
#include "captive.h"
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"

static const char *TAG = "captive";
#define AP_IP_BYTES 192, 168, 4, 1

static void task(void *arg)
{
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) {
        ESP_LOGE(TAG, "socket DNS impossible");
        vTaskDelete(NULL);
        return;
    }
    struct sockaddr_in a = {.sin_family = AF_INET, .sin_port = htons(53), .sin_addr.s_addr = htonl(INADDR_ANY)};
    if (bind(s, (struct sockaddr *)&a, sizeof a) < 0) {
        ESP_LOGE(TAG, "port 53 indisponible");
        close(s);
        vTaskDelete(NULL);
        return;
    }
    static uint8_t b[512];
    for (;;) {
        struct sockaddr_in from;
        socklen_t fl = sizeof from;
        int n = recvfrom(s, b, sizeof b - 16, 0, (struct sockaddr *)&from, &fl);
        if (n < 12) continue;
        const uint8_t *ip = (const uint8_t *)&from.sin_addr.s_addr;
        if (ip[0] != 192 || ip[1] != 168 || ip[2] != 4) continue;   // pas un client du point d'accès
        if (b[2] & 0x80) continue;                                    // une réponse, pas une question
        uint16_t qd = (uint16_t)(b[4] << 8 | b[5]);
        if (qd != 1) continue;
        // Fin de la question : nom (étiquettes) puis type et classe.
        int p = 12;
        while (p < n && b[p]) {
            if (b[p] & 0xC0) break;   // pas de compression dans une question
            p += b[p] + 1;
        }
        if (p + 5 > n || b[p]) continue;
        uint16_t qtype = (uint16_t)(b[p + 1] << 8 | b[p + 2]);
        int qend = p + 5;
        b[2] = 0x84 | (b[2] & 0x01);   // réponse, autorité, RD recopié
        b[3] = 0x00;                   // pas d'erreur (RA à 0)
        b[6] = 0;
        b[7] = 0;   // nombre de réponses, mis à 1 plus bas pour une question A
        b[8] = b[9] = b[10] = b[11] = 0;
        int len = qend;
        if (qtype == 1 || qtype == 255) {   // A ou ANY : 192.168.4.1
            static const uint8_t ans[] = {0xC0, 0x0C, 0, 1, 0, 1, 0, 0, 0, 60, 0, 4, AP_IP_BYTES};
            memcpy(b + qend, ans, sizeof ans);
            len += sizeof ans;
            b[7] = 1;
        }   // AAAA et autres : réponse vide, le téléphone se rabat sur IPv4
        sendto(s, b, len, 0, (struct sockaddr *)&from, fl);
    }
}

void captive_start(void) { xTaskCreate(task, "dns", 3072, NULL, 3, NULL); }
