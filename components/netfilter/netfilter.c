#include "netfilter.h"
#include <string.h>

#define PROTO_ICMP 1
#define PROTO_TCP 6
#define PROTO_UDP 17

bool nf_keep(const nf_rule_t *r, const uint8_t *ip, size_t n)
{
    if (n < 20 || (ip[0] >> 4) != 4) return true;
    size_t h = (size_t)(ip[0] & 0x0F) * 4;
    if (h < 20) return true;
    // Messages du serveur web à lui-même (httpd_queue_work passe par 127.0.0.1).
    if (ip[12] == 127 && ip[16] == 127) return true;
    bool peer = !memcmp(ip + 12, r->peer, 4);
    if (((ip[6] & 0x1F) << 8 | ip[7]) != 0) return peer || r->internet;   // suite d'un paquet coupé : pas de ports
    if (ip[9] == PROTO_ICMP) return peer;
    if (ip[9] != PROTO_TCP && ip[9] != PROTO_UDP) return false;
    if (n < h + 4) return true;
    uint16_t src = (uint16_t)(ip[h] << 8 | ip[h + 1]), dst = (uint16_t)(ip[h + 2] << 8 | ip[h + 3]);
    if (ip[9] == PROTO_UDP) {
        if (dst == 67 || dst == 68) return true;   // DHCP : l'adresse doit rester valable
        // GitHub : réponses DNS, et le nom trotalink.local pour l'appareil qui suit l'avancement (mDNS, DNS du portail).
        return r->internet && (src == 53 || (peer && (dst == 5353 || dst == 53)));
    }
    if (dst == 80) return peer && (!r->peer_port || src == r->peer_port);
    return r->internet && src == 443;
}
