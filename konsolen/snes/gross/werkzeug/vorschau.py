#!/usr/bin/env python3
"""Rechnet Bilder aus den fertigen Saetzen (dieselben Tabellen wie im ROM), ohne Emulator. vorschau.py SATZORDNER ZIEL.png [NR[:BLICK[:RISS]] ...]
Ersetzt kein Emulatorbild: Himmel, Staub, Sprites des Stuecks und Anzeige fehlen."""
import os, struct, sys, zlib
hier = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, hier)
from arten import *
from welt import folge, besonnt, N, HH
from grund import vor, S0, SN, OY
from tafeln import TEILT
def rgb(w): return tuple((w >> 5 * i & 31) * 255 // 31 for i in range(3))
def bild(o, nr, v=0, riss=0):
    l = lambda t: open(os.path.join(o, f"{TEILT.get(nr, nr) if t in ('tabelle', 'kacheln', 'grund') else nr:02d}_{t}.bin"), 'rb').read(); wo = lambda b: struct.unpack(f'<{len(b) // 2}H', b)
    tab = wo(l('tabelle')); kb = l('kacheln'); gr = wo(l('grund'))[v * SN * 64:]; sz = l('satz'); fa = [rgb(w) for w in wo(l('farben'))[:256]]; hi = l('himmel'); req = l('requisiten')[v * 15:]; ba = l('baum')
    px = [[rgb(hi[y * 5 + 3] | hi[y * 5 + 4] << 8)] * 256 for y in range(208)]; W = {}; R = {}
    for h in range(HH):
        for d in range(1, 16):
            for x in range(1, 16):
                c = h * 256 + d * 16 + x; z = sz[c]; r = sz[2560 + c]; p = vor(v, x, d) + (h,)
                if r & 48: R[p] = r >> 4 & 3
                if z and z != 255:
                    if r & 15 and z & 31 in KEILE: z = (KERN_KEIL if z & 31 in (WALM_K, KEIL_KL, KEIL_KH, KEIL_KB) else ZUB_KEIL)[(r - 1 + 2 * v) & 7]
                    W[p] = z | (riss << 5 if z & 31 not in SCHUTT_ else 0)
    da = lambda x, d, h: (x, d, h) in W; wand = lambda x, d: x == 0 or d == 0
    def kachel(e, X, Y):
        n = (e & 1023) * 32; p = e >> 10 & 7
        for y in range(8):
            for x in range(8):
                qx = 7 - x if e & 0x4000 else x; qy = 7 - y if e & 0x8000 else y
                f = sum((kb[n + qy * 2 + b] >> 7 - qx & 1) << b | (kb[n + 16 + qy * 2 + b] >> 7 - qx & 1) << b + 2 for b in (0, 1))
                if f and 0 <= X + x < 256 and 0 <= Y + y < 208: px[Y + y][X + x] = fa[p * 16 + f]
    for s in range(S0, S0 + SN):
        for c in range(-16, 16):
            n = (s - S0) * 32 + c + 16; e = gr[n]
            for x, d, h, a in folge(c, s):
                if h < 0:
                    if 0 < x < 16 and 0 < d < 16 and not besonnt(da, x, d, 0): e = gr[n + SN * 32]
                    break
                z = W.get((x, d, h))
                if z is None or a in LEER.get(z & 31, ()): continue
                q = lambda dx, dd, dh: da(x + dx, d + dd, h + dh)
                f1 = (q(-1, 0, 1), q(0, -1, 1), not q(0, 0, 1), q(0, 1, -1) or h == 0, not q(0, 0, 1), q(1, 0, -1) or h == 0)[a]
                p = ((0, 1), (1, 0), (-1, 0), (1, 0), (0, -1), (0, 1))[a]; f2 = not (q(*p, 0) or wand(x + p[0], d + p[1]))
                l_ = (x, d, h + 1) if a < 2 else (x, d + 1, h) if a < 4 else (x + 1, d, h)
                e = tab[z & 127 | a << 7 | f1 << 10 | f2 << 11 | R.get(l_, 0) << 12 | (besonnt(da, *l_) if a < 4 else 0) << 14]; break
            kachel(e, 128 + 8 * c, OY + 4 * s)
    for i in range(5):
        X, Y, b = req[i * 3:i * 3 + 3]
        if b or Y > 207: continue
        for y in range(32):
            for x in range(32):
                n = (y // 8 * 4 + x // 8) * 32; f = sum((ba[n + y % 8 * 2 + b] >> 7 - x % 8 & 1) << b | (ba[n + 16 + y % 8 * 2 + b] >> 7 - x % 8 & 1) << b + 2 for b in (0, 1))
                if f and Y + y < 208 and X + x < 256: px[Y + y][X + x] = fa[128 + 5 * 16 + f]
    return px
SCHUTT_ = {SCHUTT, SCHUTT2, SCHUTT3}
def png(ziel, z):
    b = len(z[0]); roh = b''.join(b'\0' + bytes(v for p in r for v in p) for r in z); t = lambda n, d: struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
    open(ziel, 'wb').write(b'\x89PNG\r\n\x1a\n' + t(b'IHDR', struct.pack('>2I5B', b, len(z), 8, 2, 0, 0, 0)) + t(b'IDAT', zlib.compress(roh)) + t(b'IEND', b''))
def bogen(ziel, bilder, spalten=3, mal=2):
    o = []
    for i in range(0, len(bilder), spalten):
        q = bilder[i:i + spalten]; q += [[[(20, 20, 20)] * len(bilder[0][0])] * len(bilder[0])] * (spalten - len(q))
        for y in range(len(q[0])): z = [p for b in q for p in b[y] for _ in range(mal)] ; o += [z] * mal
    png(ziel, o)
if __name__ == '__main__':
    from multiprocessing import Pool
    a = [(sys.argv[1],) + tuple(int(q) for q in n.split(':')) for n in sys.argv[3:]]
    with Pool(4) as p: b = p.starmap(bild, a, 1)
    bogen(sys.argv[2], b, 2 if len(b) in (2, 4) else 3 if len(b) > 1 else 1, 3 if len(b) == 1 else 2)
