#include "journal.h"
#include <string.h>

#define MAGIC 0x324A4C54u   // "TLJ2" (TLJ1 : sans octet de validation, secteurs ignorés puis effacés)
#define OK 0xA5             // octet de validation, écrit à part après un en-tête ou un enregistrement complet
#define WIN 256             // lecture par fenêtres (relais : pile de la tâche web)

static void wr16(uint8_t *b, uint16_t v) { b[0] = (uint8_t)v; b[1] = (uint8_t)(v >> 8); }
static void wr32(uint8_t *b, uint32_t v) { wr16(b, (uint16_t)v); wr16(b + 2, (uint16_t)(v >> 16)); }
static uint16_t rd16(const uint8_t *b) { return (uint16_t)(b[0] | b[1] << 8); }
static uint32_t rd32(const uint8_t *b) { return rd16(b) | (uint32_t)rd16(b + 2) << 16; }

typedef struct {
    uint32_t seq, seg, seg_t;
} hdr_t;

// En-tête du secteur s : 1 valide, 0 absent (secteur vierge, autre contenu ou écriture coupée), -1 flash illisible.
// L'octet de validation n'est écrit qu'une fois l'en-tête écrit : s'il n'a pas exactement sa valeur (coupure pendant
// l'une ou l'autre écriture, octet à moitié programmé), l'en-tête ne compte pas.
static int hdr_at(const journal_t *j, uint16_t s, hdr_t *h)
{
    uint8_t b[JR_HDR];
    if (!j->f.read(j->f.ctx, (uint32_t)s * JR_SECTOR, b, JR_HDR)) return -1;
    if (rd32(b) != MAGIC || b[JR_HDR - 1] != OK) return 0;
    h->seq = rd32(b + 4);
    h->seg = rd32(b + 8);
    h->seg_t = rd32(b + 12);
    return h->seq != 0xFFFFFFFFu;
}

static bool read_hdr(const journal_t *j, uint16_t s, hdr_t *h) { return hdr_at(j, s, h) == 1; }

// Lecteur d'un secteur par fenêtres de WIN octets.
typedef struct {
    const journal_t *j;
    uint32_t base, pos, wstart;
    uint32_t wlen;
    uint8_t w[WIN];
} reader_t;

static bool get(reader_t *r, uint32_t off, uint8_t *out, uint32_t n)
{
    if (off + n > JR_SECTOR) return false;
    if (off < r->wstart || off + n > r->wstart + r->wlen) {
        r->wstart = off;
        r->wlen = JR_SECTOR - off < WIN ? JR_SECTOR - off : WIN;
        if (!r->j->f.read(r->j->f.ctx, r->base + off, r->w, r->wlen)) return false;
    }
    memcpy(out, r->w + (off - r->wstart), n);
    return true;
}

// Taille de l'enregistrement qui commence à off, octet de validation compris (0 : fin, octet invalide ou
// enregistrement inachevé). b reçoit ses octets.
static uint32_t next_rec(reader_t *r, uint32_t off, uint8_t *b)
{
    if (!get(r, off, b, 1)) return 0;
    uint32_t n;
    switch (b[0]) {
    case JR_SEG:
        if (!get(r, off + 1, b + 1, 1) || b[1] < 8 || b[1] > 8 + JR_TEXT_MAX) return 0;
        n = 2u + b[1];
        break;
    case JR_EVT:
        if (!get(r, off + 1, b + 1, 3) || b[3] > JR_TEXT_MAX) return 0;
        n = 4u + b[3];
        break;
    case JR_PT: n = 8; break;
    case JR_TIME: n = 7; break;
    case JR_GAP: n = 5; break;
    case JR_HR: n = 3; break;
    default: return 0;
    }
    // Octet de validation exactement à OK : l'enregistrement a été écrit en entier avant lui (écritures successives).
    uint8_t c;
    return get(r, off, b, n) && get(r, off + n, &c, 1) && c == OK ? n + 1 : 0;
}

static bool sector_blank(const journal_t *j, uint16_t s)
{
    uint8_t b[64];
    for (uint32_t o = 0; o < JR_SECTOR; o += sizeof b) {
        if (!j->f.read(j->f.ctx, (uint32_t)s * JR_SECTOR + o, b, sizeof b)) return false;
        for (size_t i = 0; i < sizeof b; i++)
            if (b[i] != 0xFF) return false;
    }
    return true;
}

static bool make_blank(journal_t *j, uint16_t s)
{
    if (j->ready == s + 1u) return true;
    if (!sector_blank(j, s) && !j->f.erase(j->f.ctx, (uint32_t)s * JR_SECTOR)) return false;
    j->ready = (uint16_t)(s + 1u);
    return true;
}

bool jr_mount(journal_t *j, const jr_flash_t *f, uint16_t nsec)
{
    memset(j, 0, sizeof *j);
    j->f = *f;
    j->nsec = nsec;
    j->belt = j->cmd = 0xFFFF;
    bool any = false;
    hdr_t h, best = {0};
    for (uint16_t s = 0; s < nsec; s++) {
        int k = hdr_at(j, s, &h);
        if (k < 0) return false;   // illisible : surtout pas « vide », le 1er enregistrement effacerait l'historique
        if (k && (!any || h.seq > best.seq)) {
            any = true;
            best = h;
            j->head = s;
        }
    }
    j->ok = true;
    if (!any) return true;   // vide : le 1er enregistrement ouvre le secteur 0
    // Fin du secteur en cours : séance, temps et dernier point repris de ses enregistrements.
    j->seq = best.seq;
    j->seg = best.seg;
    j->seg_t = best.seg_t;
    reader_t r = {.j = j, .base = (uint32_t)j->head * JR_SECTOR, .wlen = 0, .wstart = 0};
    uint8_t b[2 + 8 + JR_TEXT_MAX];
    uint32_t off = JR_HDR, n;
    while ((n = next_rec(&r, off, b)) != 0) {
        switch (b[0]) {
        case JR_SEG: j->seg++; j->seg_t = 0; j->seg_points = false; j->belt = j->cmd = 0xFFFF; break;
        case JR_EVT: j->seg_t += rd16(b + 1); break;
        case JR_PT:
            j->seg_t += rd16(b + 1);
            j->belt = rd16(b + 3);
            j->cmd = rd16(b + 5);
            j->seg_points = j->sec_pt = true;
            break;
        case JR_TIME: j->seg_t += rd16(b + 1); break;
        case JR_GAP: j->seg_t += rd32(b + 1); break;
        case JR_HR: j->seg_t += b[1]; j->seg_points = true; break;
        }
        off += n;
    }
    uint8_t c = 0;
    // Octet suivant pas vierge (écriture coupée) : on repart dans un secteur neuf.
    j->off = off < JR_SECTOR && get(&r, off, &c, 1) && c == 0xFF ? off : JR_SECTOR;
    return true;
}

bool jr_open(journal_t *j, const jr_flash_t *f, uint16_t nsec, bool clean)
{
    if (!clean) {
        memset(j, 0, sizeof *j);
        j->f = *f;
        j->nsec = nsec;
        if (!jr_erase_all(j)) {
            j->ok = false;   // fermé ; f et nsec gardés pour un nouvel effacement (remise à zéro suivante)
            return false;
        }
    }
    return jr_mount(j, f, nsec);
}

static bool try3(bool (*f)(void *), void *ctx)
{
    for (int i = 0; i < 3; i++)
        if (f(ctx)) return true;
    return false;
}

jr_reset_t jr_factory(const jr_reset_ops_t *ops)
{
    // Le journal n'est touché qu'une fois la marque partie (retirée, ou avec toute la NVS) : une coupure pendant son
    // effacement ne peut plus laisser « marque + anciennes séances ».
    bool settings = false;
    if (!try3(ops->unmark, ops->ctx)) {
        settings = try3(ops->erase_settings, ops->ctx);
        if (!settings) return JR_RESET_UNSAFE;   // rien n'a été effacé
    }
    bool erased = try3(ops->erase_journal, ops->ctx);
    if (!settings) settings = try3(ops->erase_settings, ops->ctx);
    if (!settings) return JR_RESET_SETTINGS_KEPT;
    return erased ? JR_RESET_OK : JR_RESET_JOURNAL_KEPT;
}

static bool new_sector(journal_t *j)
{
    uint16_t next = j->off ? (uint16_t)((j->head + 1u) % j->nsec) : j->head;
    if (!make_blank(j, next)) return false;
    uint8_t h[JR_HDR];
    wr32(h, MAGIC);
    wr32(h + 4, j->seq + 1);
    wr32(h + 8, j->seg);
    wr32(h + 12, j->seg_t);
    h[JR_HDR - 1] = OK;
    uint32_t a = (uint32_t)next * JR_SECTOR;
    if (!j->f.write(j->f.ctx, a, h, JR_HDR - 1) || !j->f.write(j->f.ctx, a + JR_HDR - 1, h + JR_HDR - 1, 1)) return false;
    j->ready = 0;
    j->head = next;
    j->off = JR_HDR;
    j->seq++;
    j->sec_pt = false;   // le lecteur repart de zéro à chaque secteur : il faudra un point complet
    j->belt = j->cmd = 0xFFFF;
    return true;
}

static void put(journal_t *j, const uint8_t *b, uint32_t n)
{
    if (!j->ok) return;
    if ((j->off == 0 || j->off + n + 1 > JR_SECTOR) && !new_sector(j)) {
        j->ok = false;   // flash en défaut : plus rien (jamais de boucle d'erreurs)
        return;
    }
    // Enregistrement, puis son octet de validation dans une 2e écriture : une coupure entre les deux, ou pendant l'une
    // d'elles, laisse un enregistrement que la lecture refuse.
    static const uint8_t ok = OK;
    uint32_t a = (uint32_t)j->head * JR_SECTOR + j->off;
    if (!j->f.write(j->f.ctx, a, b, n) || !j->f.write(j->f.ctx, a + n, &ok, 1)) {
        j->off = JR_SECTOR;   // octets peut-être à moitié écrits : secteur neuf au prochain
        return;
    }
    j->off += n + 1;
}

// Temps écoulé depuis le dernier enregistrement (0,1 s) ; un écart de plus de 6553,5 s passe par un GAP.
static uint32_t advance(journal_t *j, uint32_t now_ms)
{
    uint32_t dt = (now_ms - j->last_ms) / 100u;
    if ((int32_t)(now_ms - j->last_ms) < 0) dt = 0;
    j->last_ms += dt * 100u;
    if (dt > 0xFFFF) {
        uint8_t b[5] = {JR_GAP};
        wr32(b + 1, dt);
        put(j, b, sizeof b);
        j->seg_t += dt;
        dt = 0;
    }
    return dt;
}

void jr_segment(journal_t *j, uint32_t now_ms, uint32_t epoch, uint32_t uptime_s, const char *text, bool force)
{
    if (!j->ok || (!force && !j->seg_points)) return;
    size_t n = strlen(text);
    if (n > JR_TEXT_MAX) n = JR_TEXT_MAX;
    uint8_t b[2 + 8 + JR_TEXT_MAX];
    b[0] = JR_SEG;
    b[1] = (uint8_t)(8 + n);
    wr32(b + 2, epoch);
    wr32(b + 6, uptime_s);
    memcpy(b + 10, text, n);
    put(j, b, 10 + n);   // l'en-tête d'un secteur neuf porte encore la séance d'avant : SEG la termine
    j->seg++;
    j->seg_t = 0;
    j->last_ms = now_ms;
    j->seg_points = false;
    j->belt = j->cmd = 0xFFFF;
}

void jr_event(journal_t *j, uint32_t now_ms, const char *text)
{
    if (!j->ok) return;
    uint32_t dt = advance(j, now_ms);
    size_t n = strlen(text);
    if (n > JR_TEXT_MAX) n = JR_TEXT_MAX;
    uint8_t b[4 + JR_TEXT_MAX];
    b[0] = JR_EVT;
    wr16(b + 1, (uint16_t)dt);
    b[3] = (uint8_t)n;
    memcpy(b + 4, text, n);
    put(j, b, 4 + n);
    j->seg_t += dt;
}

void jr_point(journal_t *j, uint32_t now_ms, uint16_t belt_cs, uint16_t cmd_cs, uint8_t hr)
{
    if (!j->ok) return;
    uint32_t dt = advance(j, now_ms);
    // Point court seulement dans un secteur qui a déjà un point complet et qu'il ne remplira pas : le lecteur repart
    // de zéro à chaque secteur et ne saurait pas la vitesse.
    bool opens = j->off == 0 || j->off + 3 + 1 > JR_SECTOR;
    if (j->seg_points && j->sec_pt && !opens && belt_cs == j->belt && cmd_cs == j->cmd && dt <= 0xFF) {
        uint8_t b[3] = {JR_HR, (uint8_t)dt, hr};
        put(j, b, sizeof b);
    } else {
        uint8_t b[8] = {JR_PT};
        wr16(b + 1, (uint16_t)dt);
        wr16(b + 3, belt_cs);
        wr16(b + 5, cmd_cs);
        b[7] = hr;
        put(j, b, sizeof b);
        j->belt = belt_cs;
        j->cmd = cmd_cs;
        j->sec_pt = true;
    }
    j->seg_t += dt;
    j->seg_points = true;
}

void jr_time(journal_t *j, uint32_t now_ms, uint32_t epoch)
{
    if (!j->ok) return;
    uint32_t dt = advance(j, now_ms);
    uint8_t b[7] = {JR_TIME};
    wr16(b + 1, (uint16_t)dt);
    wr32(b + 3, epoch);
    put(j, b, sizeof b);
    j->seg_t += dt;
}

void jr_prepare(journal_t *j)
{
    if (!j->ok || j->off == 0) return;
    uint16_t next = (uint16_t)((j->head + 1u) % j->nsec);
    if (!make_blank(j, next)) j->ok = false;
}

// Secteur qu'on n'arrive pas à effacer : tout à zéro (l'écriture ne fait que passer des 1 à 0), plus d'en-tête lisible.
static bool zero_fill(journal_t *j, uint16_t s)
{
    static const uint8_t z[256];
    for (uint32_t o = 0; o < JR_SECTOR; o += sizeof z)
        if (!j->f.write(j->f.ctx, (uint32_t)s * JR_SECTOR + o, z, sizeof z)) return false;
    return true;
}

bool jr_erase_all(journal_t *j)
{
    bool all = true, first = false;
    for (uint16_t s = 0; s < j->nsec; s++) {
        bool erased = j->f.erase(j->f.ctx, (uint32_t)s * JR_SECTOR);
        if (s == 0) first = erased;
        if (!erased && !zero_fill(j, s)) all = false;
    }
    jr_flash_t f = j->f;
    uint16_t n = j->nsec;
    memset(j, 0, sizeof *j);
    j->f = f;
    j->nsec = n;
    j->ok = all;   // un secteur encore lisible : plus rien n'est écrit (l'appelant le signale)
    j->belt = j->cmd = 0xFFFF;
    j->ready = first ? 1 : 0;   // secteur 0 vierge seulement si son effacement a réussi
    return all;
}

void jr_iter(const journal_t *j, bool (*cb)(const jr_rec_t *r, void *ctx), void *ctx)
{
    if (!j->ok || j->off == 0) return;
    // Secteurs du plus ancien au plus récent : n° croissants à partir du secteur qui suit le secteur en cours.
    for (uint16_t k = 1; k <= j->nsec; k++) {
        uint16_t s = (uint16_t)((j->head + k) % j->nsec);
        hdr_t h;
        if (!read_hdr(j, s, &h) || h.seq > j->seq) continue;
        reader_t r = {.j = j, .base = (uint32_t)s * JR_SECTOR, .wlen = 0, .wstart = 0};
        jr_rec_t rec;
        memset(&rec, 0, sizeof rec);
        rec.seg = h.seg;
        rec.t = h.seg_t;
        uint8_t b[2 + 8 + JR_TEXT_MAX];
        uint32_t off = JR_HDR, n;
        uint32_t end = s == j->head ? j->off : JR_SECTOR;
        while (off < end && (n = next_rec(&r, off, b)) != 0) {
            off += n;
            rec.type = (jr_type_t)b[0];
            rec.text[0] = 0;
            switch (b[0]) {
            case JR_SEG:
                rec.seg++;
                rec.t = 0;
                rec.epoch = rd32(b + 2);
                rec.uptime_s = rd32(b + 6);
                memcpy(rec.text, b + 10, b[1] - 8u);
                rec.text[b[1] - 8u] = 0;
                rec.belt = rec.cmd = 0;
                break;
            case JR_EVT:
                rec.t += rd16(b + 1);
                memcpy(rec.text, b + 4, b[3]);
                rec.text[b[3]] = 0;
                break;
            case JR_PT:
                rec.t += rd16(b + 1);
                rec.belt = rd16(b + 3);
                rec.cmd = rd16(b + 5);
                rec.hr = b[7];
                break;
            case JR_TIME:
                rec.t += rd16(b + 1);
                rec.epoch = rd32(b + 3);
                break;
            case JR_GAP:
                rec.t += rd32(b + 1);
                continue;   // rien à montrer
            case JR_HR:
                rec.t += b[1];
                rec.hr = b[2];
                rec.type = JR_PT;   // point complet pour le lecteur (vitesse et consigne inchangées)
                break;
            }
            if (!cb(&rec, ctx)) return;
        }
    }
}

uint32_t jr_used(const journal_t *j)
{
    if (!j->ok || j->off == 0) return 0;
    uint32_t n = 0;
    hdr_t h;
    for (uint16_t s = 0; s < j->nsec; s++)
        if (s != j->head && read_hdr(j, s, &h)) n += JR_SECTOR;
    return n + j->off;
}
