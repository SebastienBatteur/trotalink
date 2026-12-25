// Inclus par lwIP lui-même (ESP_IDF_LWIP_HOOK_FILENAME, relay/src/CMakeLists.txt) : rien d'autre ici.
#pragma once
struct pbuf;
struct netif;
int quiet_ip4_input(struct pbuf *p, struct netif *in);
#define LWIP_HOOK_IP4_INPUT quiet_ip4_input
