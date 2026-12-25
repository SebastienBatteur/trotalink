#pragma once
#include <stdint.h>
void web_start(void);
// Mise à jour qui commence : ferme les connexions des autres appareils (port 0 : garde toutes celles de ip).
void web_drop_others(const uint8_t ip[4], uint16_t port);
