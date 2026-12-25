#pragma once
#include <stdint.h>
void console_start(void);
void console_tick(uint32_t now);   // abandonne un transfert vers le relais quand le PC se tait
