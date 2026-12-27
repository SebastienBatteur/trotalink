# SPDX-License-Identifier: AGPL-3.0-or-later
# Vidéo muette de la page du boîtier (« Garder l'écran allumé ») : fabriquée ici, sans encodeur ni fichier extérieur.
#
# La page est en http : les navigateurs y refusent l'API Wake Lock (réservée au https). Ils gardent l'écran allumé pendant
# la lecture d'une vidéo ; Safari exige une piste son non coupée et pas d'attribut « loop ». D'où 20 s de gris
# (H.264 baseline, 2 images/s) avec un son AAC silencieux.
#
#   python tools/veille_video.py            affiche la constante JavaScript VEILLE de relay/src/web/index.html
#   python tools/veille_video.py x.mp4      écrit la vidéo (pour l'essayer dans un lecteur)
import base64
import struct
import sys

W, H, FPS, SECONDS, RATE = 160, 96, 2, 20, 44100


class Bits:
    def __init__(self):
        self.s = ""

    def u(self, n, v):
        self.s += format(v, "0%db" % n)
        return self

    def ue(self, *vals):
        for v in vals:
            b = format(v + 1, "b")
            self.s += "0" * (len(b) - 1) + b
        return self

    def bytes(self, stop=True):
        s = self.s + ("1" if stop else "")
        s += "0" * (-len(s) % 8)
        return bytes(int(s[i:i + 8], 2) for i in range(0, len(s), 8))


def nal(head, bits):
    """Unité NAL, avec les octets d'échappement 00 00 03."""
    out, zeros = bytearray([head]), 0
    for b in bits.bytes():
        if zeros >= 2 and b <= 3:
            out.append(3)
            zeros = 0
        out.append(b)
        zeros = zeros + 1 if b == 0 else 0
    return bytes(out)


def video():
    mbs = (W // 16) * (H // 16)
    sps = Bits().u(8, 66).u(8, 0xC0).u(8, 10).ue(0, 0, 2, 1).u(1, 0).ue(W // 16 - 1, H // 16 - 1).u(1, 1).u(1, 1).u(1, 0).u(1, 0)
    pps = Bits().ue(0, 0).u(1, 0).u(1, 0).ue(0, 0, 0).u(1, 0).u(2, 0).ue(0, 0, 0).u(1, 1).u(1, 0).u(1, 0)
    # Image clé : tranche I, sans filtre ; chaque bloc Intra 16x16 « moyenne », sans résidu = gris uni.
    idr = Bits().ue(0, 7, 0).u(4, 0).ue(0).u(1, 0).u(1, 0).ue(0, 1)
    for _ in range(mbs):
        idr.ue(3, 0, 0).u(1, 1)
    frames = [nal(0x65, idr)]
    for i in range(1, FPS * SECONDS):   # images suivantes : identiques (tous les blocs sautés)
        frames.append(nal(0x41, Bits().ue(0, 5, 0).u(4, i % 16).u(1, 0).u(1, 0).u(1, 0).ue(0, 1).ue(mbs)))
    return nal(0x67, sps), nal(0x68, pps), [struct.pack(">I", len(f)) + f for f in frames]


def silence():
    """Trame AAC-LC mono sans aucune bande : silence, 4 octets."""
    b = Bits().u(3, 0).u(4, 0).u(8, 0).u(1, 0).u(2, 0).u(1, 0).u(6, 0).u(1, 0).u(3, 0).u(3, 7)
    return b.bytes(stop=False)


def box(kind, *parts):
    data = b"".join(parts)
    return struct.pack(">I", 8 + len(data)) + kind + data


def full(kind, *parts, flags=0):
    return box(kind, struct.pack(">I", flags), *parts)


def u32(*v):
    return struct.pack(">%dI" % len(v), *v)


def desc(tag, data):
    return bytes([tag, len(data)]) + data


MATRIX = u32(0x10000, 0, 0, 0, 0x10000, 0, 0, 0, 0x40000000)


def trak(tid, dur_ms, scale, dur, handler, name, head, entry, stts, sizes, offset, sync, size):
    tkhd = full(b"tkhd", u32(0, 0, tid, 0, dur_ms, 0, 0), struct.pack(">HHHH", 0, 0, 0 if size else 0x100, 0), MATRIX,
                u32(size[0] << 16, size[1] << 16) if size else u32(0, 0), flags=3)
    mdhd = full(b"mdhd", u32(0, 0, scale, dur), struct.pack(">HH", 0x55C4, 0))
    hdlr = full(b"hdlr", u32(0), handler, u32(0, 0, 0), name + b"\0")
    dinf = box(b"dinf", full(b"dref", u32(1), full(b"url ", flags=1)))
    n = len(sizes)
    same = len(set(sizes)) == 1
    stbl = box(b"stbl", full(b"stsd", u32(1), entry), full(b"stts", u32(1, n, stts)),
               full(b"stss", u32(1, 1)) if sync else b"", full(b"stsc", u32(1, 1, n, 1)),
               full(b"stsz", u32(sizes[0], n)) if same else full(b"stsz", u32(0, n, *sizes)), full(b"stco", u32(1, offset)))
    return box(b"trak", tkhd, box(b"mdia", mdhd, hdlr, box(b"minf", head, dinf, stbl)))


def build():
    sps, pps, frames = video()
    aac = silence()
    n_aac = SECONDS * RATE // 1024 // 3 * 3   # multiple de 3 : 12 octets = 16 caractères en base64, répétés par la page
    avcc = box(b"avcC", bytes([1, sps[1], sps[2], sps[3], 0xFF, 0xE1]), struct.pack(">H", len(sps)), sps, b"\1", struct.pack(">H", len(pps)), pps)
    avc1 = box(b"avc1", bytes(6), struct.pack(">H", 1), bytes(16), struct.pack(">HH", W, H), u32(0x480000, 0x480000, 0),
               struct.pack(">H", 1), bytes(32), struct.pack(">Hh", 24, -1), avcc)
    asc = Bits().u(5, 2).u(4, 4).u(4, 1).u(3, 0).bytes(stop=False)   # AAC-LC, 44,1 kHz, mono
    dec = desc(4, bytes([0x40, 0x15, 0, 0, 0]) + u32(2000, 2000) + desc(5, asc))
    esds = full(b"esds", desc(3, struct.pack(">HB", 1, 0) + dec + desc(6, b"\2")))
    mp4a = box(b"mp4a", bytes(6), struct.pack(">H", 1), bytes(8), struct.pack(">HHHH", 1, 16, 0, 0), u32(RATE << 16), esds)
    ms = SECONDS * 1000

    def head(at):
        v = trak(1, ms, 1000, ms, b"vide", b"v", full(b"vmhd", bytes(8), flags=1), avc1, 1000 // FPS, [len(f) for f in frames], at, True, (W, H))
        a = trak(2, n_aac * 1024 * 1000 // RATE, RATE, n_aac * 1024, b"soun", b"a", full(b"smhd", bytes(4)), mp4a, 1024, [len(aac)] * n_aac,
                 at + sum(map(len, frames)), False, None)
        mvhd = full(b"mvhd", u32(0, 0, 1000, ms, 0x10000), struct.pack(">HH", 0x100, 0), u32(0, 0), MATRIX, bytes(24), u32(3))
        return box(b"ftyp", b"isom", u32(0x200), b"isomiso2avc1mp41") + box(b"moov", mvhd, v, a)

    size = len(head(0)) + 8
    pad = -(size + 8 + sum(map(len, frames))) % 3   # début (sans le son) multiple de 3 octets
    free = box(b"free", bytes(pad))
    at = size + len(free)
    body = b"".join(frames)
    start = head(at) + free + struct.pack(">I", 8 + len(body) + len(aac) * n_aac) + b"mdat" + body
    assert len(head(at)) + len(free) + 8 == at and len(start) % 3 == 0 and len(aac) == 4
    return start, aac * 3, n_aac // 3


if __name__ == "__main__":
    first, chunk, count = build()
    if len(sys.argv) > 1:
        open(sys.argv[1], "wb").write(first + chunk * count)
    else:
        print("const VEILLE=/*x*/'data:video/mp4;base64,%s'+/*x*/'%s'.repeat(%d);"
              % (base64.b64encode(first).decode(), base64.b64encode(chunk).decode(), count))
