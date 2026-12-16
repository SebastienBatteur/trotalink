#include "link.h"
#include <string.h>

uint16_t link_crc16(const uint8_t *b, size_t n, uint16_t crc)
{
    for (size_t i = 0; i < n; i++) {
        crc ^= (uint16_t)b[i] << 8;
        for (int k = 0; k < 8; k++) crc = (uint16_t)((crc & 0x8000) ? (crc << 1) ^ 0x1021 : (crc << 1));
    }
    return crc;
}

size_t link_encode(uint8_t type, const uint8_t *payload, size_t len, uint8_t *out, size_t out_len)
{
    if (len > LINK_MAX_PAYLOAD || out_len < len + 6) return 0;
    out[0] = LINK_SYNC1;
    out[1] = LINK_SYNC2;
    out[2] = type;
    out[3] = (uint8_t)len;
    if (len) memcpy(out + 4, payload, len);
    uint16_t c = link_crc16(out + 2, len + 2, 0xFFFF);
    out[4 + len] = (uint8_t)(c & 0xFF);
    out[5 + len] = (uint8_t)(c >> 8);
    return len + 6;
}

enum { S_SYNC1, S_SYNC2, S_TYPE, S_LEN, S_DATA, S_CRC1, S_CRC2 };

void link_parser_init(link_parser_t *p) { memset(p, 0, sizeof(*p)); }

bool link_parser_feed(link_parser_t *p, uint8_t b)
{
    switch (p->state) {
    case S_SYNC1:
        if (b == LINK_SYNC1) p->state = S_SYNC2;
        return false;
    case S_SYNC2:
        if (b == LINK_SYNC2) p->state = S_TYPE;
        else if (b != LINK_SYNC1) p->state = S_SYNC1;
        return false;
    case S_TYPE:
        p->type = b;
        p->state = S_LEN;
        return false;
    case S_LEN:
        if (b > LINK_MAX_PAYLOAD) {
            p->frames_bad++;
            p->state = S_SYNC1;
            return false;
        }
        p->len = b;
        p->pos = 0;
        p->state = b ? S_DATA : S_CRC1;
        return false;
    case S_DATA:
        p->buf[p->pos++] = b;
        if (p->pos >= p->len) p->state = S_CRC1;
        return false;
    case S_CRC1:
        p->crc_lo = b;
        p->state = S_CRC2;
        return false;
    case S_CRC2: {
        p->state = S_SYNC1;
        uint8_t hdr[2] = {p->type, p->len};
        uint16_t c = link_crc16(hdr, 2, 0xFFFF);
        c = link_crc16(p->buf, p->len, c);
        if (c == (uint16_t)(p->crc_lo | (b << 8))) {
            p->frames_ok++;
            return true;
        }
        p->frames_bad++;
        return false;
    }
    default:
        p->state = S_SYNC1;
        return false;
    }
}

void link_msg_init(link_msg_rx_t *r, uint8_t *buf, size_t cap)
{
    memset(r, 0, sizeof *r);
    r->buf = buf;
    r->cap = cap;
}

bool link_msg_feed(link_msg_rx_t *r, const uint8_t *p, size_t n)
{
    if (n < LINK_MSG_HDR) return false;
    uint8_t kind = p[0], id = p[1], seq = p[2];
    bool last = p[3] & 1;
    if (seq == 0) {
        r->active = true;
        r->kind = kind;
        r->id = id;
        r->len = 0;
    } else if (!r->active || kind != r->kind || id != r->id || seq != (uint8_t)(r->seq + 1)) {
        r->active = false;
        return false;
    }
    r->seq = seq;
    size_t d = n - LINK_MSG_HDR;
    if (r->len + d + 1 > r->cap) {   // + 1 : zéro final pour les textes
        r->active = false;
        return false;
    }
    memcpy(r->buf + r->len, p + LINK_MSG_HDR, d);
    r->len += d;
    r->buf[r->len] = 0;
    if (!last) return false;
    r->active = false;
    return true;
}
