#!/usr/bin/env python3
"""Kleider der zwoelf Level: Texturen, Fassaden, Boeden, Horizonte, Bilder der Umgebung. Kein fremdes Bildmaterial.
  kleid.py RUHE.bin AUS.bin AUS.h [VORSCHAU.png]
AUS.bin liegt in der EXE dort, wo spaeter .bss steht (kleid.ld), und wandert beim Start ins VRAM (kleid_laden in kleid.c).
Wandtextur: 32x32 Punkte fuer 2x2 Bloecke, dazu dieselbe doppelt so fein fuer die Naehe. Eintraege 1-12 Farben, nach Helligkeit geordnet,
13-15 Risse Stufe 1-3: Solange sie nicht dran sind, haben sie die haeufigste Farbe darunter."""
import importlib.util, math, random, struct, sys, zlib
from pathlib import Path
H = Path(__file__).resolve().parent; W = H.parents[2]
def hole(name, pfad):
    s = importlib.util.spec_from_file_location(name, pfad); m = importlib.util.module_from_spec(s); s.loader.exec_module(m); return m
G = hole('grafik', H / 'grafik.py'); X = hole('texturen', W / 'erweiterung/gebaeude/bild/texturen.py')
T = dict(X.T); mal, misch, zz, n1, n2, n3 = X.mal, X.misch, X.zz, X.n1, X.n2, X.n3
klemm = G.klemm; f15 = G.f15
hell = lambda c: c[0] * .3 + c[1] * .59 + c[2] * .11

# --- Dazu, was texturen.py nicht hat ---------------------------------------------------------------
LICHT = [(255, 214, 120), (255, 196, 96), (255, 232, 160)]
def fensterwand(rahmen, wand, licht=0, laden=None):
    """Fenster 1,5 x 2 Bloecke. licht: warmer Schein mit Vorhang; laden: Farbe der Klapplaeden"""
    def f(x, y):
        if laden and 5 <= y <= 27 and (x < 5 or x > 26): return mal(laden, .74 if y % 3 == 0 else 1.05)
        if x < 5 or x > 26 or y < 4 or y > 28: return wand(x, y)
        if y > 26: return mal((214, 204, 184), 1.08 if y == 27 else .72)
        if x < 7 or x > 24 or y < 6 or x in (15, 16) or y in (13, 14): return mal(rahmen, .8 if x in (24, 16) or y == 14 else 1)
        if licht:
            c = LICHT[0]; v = min(abs(x - 7), abs(x - 24)); return mal(c, .74 if v < 3 and (x + y // 5) % 2 else 1.0 - y * .006)
        c = misch((84, 108, 142), (38, 42, 60), y / 31); return misch(c, (206, 204, 214), .45) if 0 <= (x + y * .7) % 19 < 3.4 else c
    return f
def fabrikfenster(wand, licht=0):
    def f(x, y):
        if y < 5 or y > 27 or x < 2 or x > 29: return wand(x, y)
        if y > 25: return (176, 160, 140)
        if (x - 2) % 7 == 0 or (y - 5) % 5 == 0: return (52, 50, 56)
        s = zz(x // 7, (y - 5) // 5, 31)
        if licht: return mal(LICHT[int(s * 3)], .6 + .4 * s) if s > .25 else (70, 66, 80)
        return mal((112, 128, 142), .6 + .5 * s) if s > .2 else (36, 36, 44)
    return f
def glasband(licht=0):
    def f(x, y):
        if x in (0, 31) or x == 16: return (206, 210, 214) if x != 31 else (120, 126, 134)
        if y in (0, 1): return (222, 226, 228)
        if y in (30, 31): return (94, 98, 108)
        if licht: return mal(LICHT[2], .8 + .2 * n1(x, y))
        d = (x + y) % 32; return (208, 226, 238) if d < 4 else (150, 184, 208) if d < 6 else misch((78, 124, 164), (44, 72, 108), y / 31)
    return f
def schaufenster(x, y):
    if x < 2 or x > 29 or y < 2: return (58, 78, 62) if x not in (1, 30) else (96, 122, 98)
    if y > 28: return (74, 56, 46)
    if 17 < y < 29 and x % 9 in (2, 3, 4, 5, 6): return [(196, 92, 60), (224, 176, 76), (120, 150, 92)][x // 9 % 3] if y > 20 else (112, 86, 66)
    d = (x * 2 + y) % 40; return (196, 214, 224) if d < 5 else misch((86, 116, 138), (44, 56, 76), y / 31)
def uhr_nacht(wand):
    u = T['UHR']
    def f(x, y):
        d = math.hypot(x - 15.5, y - 15.5); c = u(x, y); return wand(x, y) if d > 13.5 else (255, 226, 150) if hell(c) > 180 else c
    return f
def stuck(x, y):                                                   # Hotelbalkon: weisse Bruestung, dahinter tuerkise Tuer
    q = y % 32
    if q in (31, 30): return (150, 156, 164)
    if q < 3: return mal((250, 246, 236), 1 if q else 1.02)
    if q > 17: return mal((250, 246, 238), .97) if x % 4 < 2 or q in (18, 19) else (120, 176, 182)
    return (236, 236, 230) if x % 16 in (0, 1, 15) else mal((64, 150, 164), 1.1 - q * .02) if x % 16 < 8 else mal((40, 96, 118), 1.15 - q * .02)
def ziegelring(a, b): return lambda x, y: a(x, y) if 8 <= y < 24 else b(x, y)
def diele(x, y): return T['BALKEN'](x, y)
def balken(x, y):                                                   # schwere Pfosten: zwei je Block, Risse laengs, dunkle Fugen
    q = x % 16; h = .92 + .16 * zz(x // 16, 9) + .1 * n1(x * 3, y * .4) + .07 * zz(x, y // 9)
    return mal((122, 84, 56), h * (.45 if q == 0 else 1.18 if q == 1 else .8 if q == 15 else .72 if zz(x, y // 13, 3) > .86 else 1))
def poolrand(x, y): return mal((226, 218, 196), .95 + .07 * n2(x, y)) if x % 16 and y % 16 else (178, 168, 150)
def pool(x, y): return mal(misch((52, 168, 186), (150, 226, 226), max(0, math.sin((x + y * 1.3) * .5 + 3 * n1(x, y))) ** 4), 1) if x % 8 and y % 8 else (40, 142, 164)
def rot_putz(x, y): return mal((176, 72, 58), 1 + .05 * n1(x, y) + .04 * n2(x, y))
def moos(b): return lambda x, y: misch(b(x, y), (86, 110, 62), klemm((y - 19) / 12 * .7 + n1(x, y) * .5, 0, .75))
def streben(x, y):                                                  # Fachwerk des Wasserturms
    return (92, 56, 50) if min(abs(x - y), abs(31 - x - y)) < 2 or x < 2 or y < 2 else T['KLINKER'](x, y)
KL = T['KLINKER']; OC = T['OCKER']; W_ = T['KALK']
# Name -> (Funktion, Fassung mit Licht oder None)
WAND = [('ZBRUCH', T['ZBRUCH']), ('HBRUCH', T['HBRUCH']), ('BBRUCH', T['BBRUCH']), ('KALKBRUCH', X.zbruch([(222, 206, 178), (190, 160, 130), (170, 120, 96)], (120, 100, 90))), ('INNEN', T['INNEN']), ('INNENB', T['INNENB']), ('DIELE', diele),
 ('GRANIT', moos(T['GRANIT'])), ('DECKPLATTE', T['DECKPLATTE']), ('ROTHOLZ', T['ROTHOLZ']), ('STROH', X.bretter((214, 170, 92), True, 4)), ('GRAUHOLZ', X.bretter((112, 156, 164), True)), ('FROT', fensterwand((244, 240, 226), T['ROTHOLZ'], 0, (236, 230, 214))),
 ('ZIEGEL', T['ZIEGEL']), ('SANDSTEIN', T['SANDSTEIN']), ('OCKER', OC), ('BIBER', T['BIBER']), ('LADENGLAS', schaufenster), ('FOCKER', fensterwand((250, 244, 228), OC, 0, (70, 112, 92))), ('MARKISE', T['MARKISE']), ('FMINT', fensterwand((246, 242, 232), T['MINT'])), ('SCHIEFER', T['SCHIEFER']),
 ('KLINKER', KL), ('KALK', W_), ('FABRIK', fabrikfenster(KL)), ('ZINK', T['ZINK']), ('TEER', T['TEER']), ('ROT', rot_putz),
 ('BALKEN', balken), ('FZIEGEL', fensterwand((238, 232, 218), T['ZIEGEL'])), ('FHELL', fensterwand((244, 238, 224), T['HELLZIEGEL'], 0, (150, 74, 58))), ('MINT', T['MINT']),
 ('BETON', T['BETON']), ('KUPFER', T['KUPFER']), ('GLASBAND', glasband()), ('BLAU', X.putz((92, 140, 190))), ('FBETON', fensterwand((236, 232, 222), T['BETON'])),
 ('FKLINKER', fensterwand((222, 208, 184), KL)), ('UHR', X.uhr(T['SANDSTEIN'])), ('ZTOR', X.tor(KL)), ('GRUENHOLZ', T['GRUENHOLZ']),
 ('HOTEL', stuck), ('TERRASSE', poolrand), ('POOL', pool), ('GELAENDER', T['GELAENDER']), ('KTORS', T['KTORS']), ('KSPITZE', T['KSPITZE']),
 ('ROHBETON', T['ROHBETON']), ('TANK', T['TANK']), ('WASSERBAND', T['WASSERBAND']), ('KFENSTER', T['KFENSTER']), ('KTOR', T['KTOR']), ('GLOCKE', T['GLOCKE']), ('WELLBLECH', T['WELLBLECH']), ('KORNBAND', T['KORNBAND']), ('KORN', T['KORN'])]
def buntlicht(x, y, n='KFENSTER', f=X.schacht): c = T[n](x, y); return c if hell(c) > 200 or f(x, y) != 2 or c == (34, 32, 44) else tuple(klemm(v * 1.55 + 24) for v in c)
LEUCHT = [('FMINT_L', 'FMINT', fensterwand((246, 242, 232), T['MINT'], 1)), ('FHELL_L', 'FHELL', fensterwand((244, 238, 224), T['HELLZIEGEL'], 1, (150, 74, 58))), ('FZIEGEL_L', 'FZIEGEL', fensterwand((238, 232, 218), T['ZIEGEL'], 1)),
 ('FKLINKER_L', 'FKLINKER', fensterwand((222, 208, 184), KL, 1)), ('UHR_L', 'UHR', uhr_nacht(T['SANDSTEIN'])), ('FABRIK_L', 'FABRIK', fabrikfenster(KL, 1)), ('KFENSTER_L', 'KFENSTER', buntlicht), ('KSPITZE_L', 'KSPITZE', lambda x, y: buntlicht(x, y, 'KSPITZE', X.spitzbogen))]
NW = len(WAND); assert NW + len(LEUCHT) <= 64, (NW, len(LEUCHT))

# --- Farben buendeln ---------------------------------------------------------------------------------
def buendeln(px, n):
    """px: Farbtupel (3 oder 6 Werte). Schnitt am breitesten Kasten, danach drei Runden Mittelwerte. -> Farben, Nummern"""
    K = [list(px)]
    while len(K) < n:
        def weit(k): return max(max(c[a] for c in k) - min(c[a] for c in k) for a in range(len(k[0])))
        i = max(range(len(K)), key=lambda i: weit(K[i]) * len(K[i]) ** .3 if len(K[i]) > 1 else 0); k = K[i]
        if weit(k) == 0: break
        a = max(range(len(k[0])), key=lambda a: max(c[a] for c in k) - min(c[a] for c in k)); m = (min(c[a] for c in k) + max(c[a] for c in k)) / 2
        K[i:i + 1] = [[c for c in k if c[a] <= m], [c for c in k if c[a] > m]]
    P = [tuple(sum(c[a] for c in k) / len(k) for a in range(len(k[0]))) for k in K]; einzeln = {}
    for c in px: einzeln[c] = einzeln.get(c, 0) + 1
    ab = lambda p, c: sum((a - b) ** 2 for a, b in zip(p, c))
    for _ in range(3):
        S = [[0] * (len(px[0]) + 1) for _ in P]
        for c, z in einzeln.items():
            i = min(range(len(P)), key=lambda i: ab(P[i], c)); S[i][-1] += z
            for a in range(len(c)): S[i][a] += c[a] * z
        P = [tuple(v / s[-1] for v in s[:-1]) if s[-1] else p for s, p in zip(S, P)]
    P.sort(key=lambda c: hell(c[:3])); nr = {c: min(range(len(P)), key=lambda i: ab(P[i], c)) for c in einzeln}
    return P, [nr[c] for c in px]
def risslinien(saat):
    """drei Stufen je Block, laufen ueber den Rand weiter -> {(x, y): Stufe}"""
    r = random.Random(saat); aus = {}
    for gx in range(2):
        for gy in range(2):
            x, y = gx * 16 + 5 + 6 * r.random(), gy * 16 + 5 + 6 * r.random(); a0 = r.random() * 6.28
            for st in range(3):
                for k in range(3 if st != 1 else 2):
                    a = a0 + st * 2.1 + k * 2.2; px, py = x, y
                    for i in range(9 + 5 * st):
                        a += r.uniform(-.34, .34); px += math.cos(a); py += math.sin(a); aus.setdefault((int(px) % 32, int(py) % 32), st)
    return aus
def fein(t, saat):
    """doppelt so fein: Kanten nachgezogen (Scale2x), Korn, Risse duenner"""
    n = 32; g = lambda x, y: t[y % n][x % n]; r = random.Random(saat); a = [[0] * 64 for _ in range(64)]
    for y in range(n):
        for x in range(n):
            p, o, re, un, li = g(x, y), g(x, y - 1), g(x + 1, y), g(x, y + 1), g(x - 1, y); q = [p] * 4
            if o != un and li != re: q = [li if li == o else p, re if o == re else p, li if li == un else p, re if un == re else p]
            a[2 * y][2 * x:2 * x + 2] = q[:2]; a[2 * y + 1][2 * x:2 * x + 2] = q[2:]
    b = [z[:] for z in a]
    for y in range(64):
        for x in range(64):
            v = a[y][x]
            if v >= 13:
                for i, j, w in ((1, 0, .75), (0, 1, .55)):
                    u = a[(y + j) % 64][(x + i) % 64]
                    if u < 13 and r.random() < w: b[y][x] = u; break
            elif r.random() < .10:                                   # Korn: eine Stufe heller oder dunkler, nur wenn die Nachbarfarbe auch vorkommt
                u = a[(y + r.choice((-1, 0, 1))) % 64][(x + r.choice((-1, 0, 1))) % 64]
                if u < 13 and abs(u - v) <= 2: b[y][x] = u
    return b
def wandbild(nr, f, licht=None):
    pu = [tuple(klemm(v) for v in f(x, y)) for y in range(32) for x in range(32)]
    if licht: pu = [c + tuple(klemm(v) for v in licht(x, y)) for c, (x, y) in zip(pu, ((x, y) for y in range(32) for x in range(32)))]
    P, I = buendeln(pu, 12); t = [[I[y * 32 + x] + 1 for x in range(32)] for y in range(32)]; ers = [0] * 3
    R = risslinien(70 + nr)
    for st in range(3):
        z = {}
        for (x, y), s in R.items():
            if s == st: z[t[y][x]] = z.get(t[y][x], 0) + 1
        ers[st] = max(z, key=z.get)
    for (x, y), s in R.items():
        c, e = P[t[y][x] - 1], P[ers[s] - 1]
        if sum((a - b) ** 2 for a, b in zip(c, e)) < 4200: t[y][x] = 13 + s
    return t, P, ers

# --- Seiten im VRAM: 256x256 Punkte zu 4 Bit --------------------------------------------------------
def seite(): return [[0] * 256 for _ in range(256)]
def legen(s, t, u, v):
    for y, z in enumerate(t): s[v + y][u:u + len(z)] = z
fern = seite(); nah = [seite() for _ in range(4)]; WP = []; vorrat = {}
licht_zu = {b: f for _, b, f in LEUCHT}
for i, (name, f) in enumerate(WAND):
    t, P, e = wandbild(i, f, licht_zu.get(name)); legen(fern, t, i % 8 * 32, i // 8 * 32); legen(nah[i >> 4], fein(t, 300 + i), i % 4 * 64, (i >> 2 & 3) * 64); WP.append((P, e))
def satz(P, e, ab=0):                                             # 16 Eintraege: Farben, dann die Ersatzfarben der Risse
    c = [f15(p[ab:ab + 3]) for p in P]; c += [c[-1]] * (12 - len(c)); return [0] + c + [c[k - 1] for k in e]
WPAL = [satz(P, e) for P, e in WP]; art_bild = list(range(NW)); maske = []
for name, b, _ in LEUCHT:
    i = [n for n, _ in WAND].index(b); P, e = WP[i]; WPAL.append(satz(P, e, 3)); art_bild.append(i)
    m = 0
    for k, p in enumerate(P):
        if hell(p[3:]) - hell(p[:3]) > 30 or (name == 'UHR_L' and hell(p[3:]) > 205): m |= 2 << k
    for k in range(3):
        if m >> e[k] & 1: m |= 1 << 13 + k
    maske.append(m)

# --- Boeden 32x32, 15 Farben ------------------------------------------------------------------------
def pf(x, y): return T['PFLASTER'](x, y)
def linie(x, y): return (226, 222, 206) if 14 <= y < 18 and x < 22 else T['ASPHALT'](x, y)
def bord(x, y): return pf(x, y) if y < 14 else (206, 200, 190) if y == 14 else (150, 146, 140) if y < 19 else (60, 58, 64) if y < 21 else T['ASPHALT'](x, y)
def gleis(x, y):
    if y in (7, 8, 23, 24): return (190, 176, 166) if y in (7, 23) else (92, 70, 60)
    return mal((104, 78, 58), .85 + .2 * zz(x, y)) if x % 16 < 7 and 3 <= y < 28 else T['SCHOTTER'](x, y)
def steg(x, y): return X.bretter((166, 134, 96), True)(x, y)
def wiese(x, y): z = zz(x, y, 77); return (240, 226, 110) if z > .992 else (238, 238, 240) if z > .984 else T['GRAS'](x, y)
def platten(x, y): return mal((196, 190, 178), (.7 if x % 16 == 0 or y % 16 == 0 else 1.05 if x % 16 == 1 or y % 16 == 1 else .96) + .05 * n2(x, y) + .08 * zz(x // 16, y // 16))
def meer(x, y): return mal(misch((26, 100, 138), (120, 200, 212), max(0, math.sin(y * .59 + 3 * n1(x, y))) ** 4), 1 + .05 * n2(x, y))
def brandung(x, y): d = y - 14 - 5 * math.sin(x * math.tau / 32) - 3 * n1(x, y); return T['SAND'](x, y) if d > 5 else mal((206, 176, 122), .82) if d > 2 else (246, 250, 250) if d > -1.5 else misch((120, 200, 206), meer(x, y), klemm(-d / 9, 0, 1))
def ufer(x, y): d = y - 15 - 3 * math.sin(x * math.tau / 16) - 2 * n1(x, y); return T['GRAS'](x, y) if d > 4 else mal((128, 116, 98), .7 + .5 * zz(x // 3, y // 2)) if d > -1 else (170, 204, 206) if d > -2.5 else T['FLUSS'](x, y)
def kai(x, y): return platten(x, y) if y > 16 else (228, 190, 70) if y > 13 and (x // 4) % 2 else (54, 52, 58) if y > 13 else (110, 106, 102) if y > 9 else mal((40, 60, 78), .7 + .3 * y / 9)
def hafenwasser(x, y): return mal(misch((36, 62, 84), (96, 130, 146), max(0, math.sin(y * .59 + 3 * n1(x, y))) ** 4), 1 + .05 * n2(x, y))
def weg(x, y): return mal((196, 164, 126), .84 + .2 * zz(x, y) + .1 * n1(x, y))
def feld(x, y): return mal(misch((96, 122, 58), (74, 104, 50), .5 + .5 * n1(x, y)), (.72 if x % 8 < 3 else 1.08) + .12 * zz(x, y))
def asche(x, y): return mal((112, 92, 84), .72 + .45 * zz(x // 2, y // 2) + .12 * n1(x, y))
BODEN = [('GRAS', T['GRAS']), ('SAND', T['SAND']), ('PFLASTER', pf), ('ASPHALT', T['ASPHALT']), ('MEER', meer), ('SCHOTTER', T['SCHOTTER']), ('KIES', T['KIES']), ('PLATTEN', platten),
         ('LINIE', linie), ('BORD', bord), ('GLEIS', gleis), ('STEG', steg), ('WIESE', wiese), ('UFER', ufer), ('BRANDUNG', brandung), ('KAI', kai), ('HAFEN', hafenwasser), ('WEG', weg), ('ASCHE', asche), ('FLUSS', T['FLUSS'])]
umw = [seite() for _ in range(5)]; UP = []; UN = []
def bild(name, f, w, h, s, u, v, n=15, leer=False, paletten=None):
    """malt f(x, y) (None = durchsichtig) auf Seite s; gibt die Nummer der Palette zurueck"""
    px = [f(x, y) for y in range(h) for x in range(w)]; da = [tuple(klemm(q) for q in c) for c in px if c is not None]; P, I = buendeln(da, n); it = iter(I)
    legen(umw[s], [[0 if px[y * w + x] is None else next(it) + 1 for x in range(w)] for y in range(h)], u, v); UP.append([0] + [f15(p) for p in P] + [1] * (15 - len(P))); UN.append(name); return len(UP) - 1
def zahlenbild(name, t, farben, s, u, v): legen(umw[s], t, u, v); UP.append([0] + [f15(c) for c in farben] + [1] * (15 - len(farben))); UN.append(name)
for i, (n, f) in enumerate(BODEN): bild('B_' + n, f, 32, 32, 2, i % 8 * 32, i // 8 * 32)

# --- Fassaden 64x64 fuer die Haeuser im Hintergrund. Eintrag 14 und 15: Fenster, die im Dunkeln leuchten koennen ------------------------
def fassade(name, wand, fe, u, v, fb=8, fh=12, ax=16, ay=20, x0=4, y0=5, sims=None):
    px = {}; lit = {}
    for y in range(64):
        for x in range(64):
            a, b = (x - x0) % ax, (y - y0) % ay; fx, fy = (x - x0) // ax, (y - y0) // ay
            if 0 <= a < fb and 0 <= b < fh and y >= y0 and x >= x0:
                if a in (0, fb - 1) or b in (0, fh - 1) or (a == fb // 2 and fb > 6): px[x, y] = fe
                else: lit[x, y] = 14 + (zz(fx, fy, 5) > .5)
            elif sims and y >= y0 and b == fh: px[x, y] = sims
            else: px[x, y] = wand(x % 32, y % 32)
    P, I = buendeln([tuple(klemm(q) for q in c) for c in px.values()], 13); t = [[0] * 64 for _ in range(64)]
    for (x, y), i in zip(px, I): t[y][x] = i + 1
    for (x, y), i in lit.items(): t[y][x] = i
    legen(umw[2], t, u, v); UP.append([0] + [f15(p) for p in P] + [1] * (13 - len(P)) + [f15((64, 78, 104)), f15((48, 56, 78))]); UN.append('F_' + name)
FASS = [('MINT', T['MINT'], (240, 236, 226)), ('ROSA', T['ROSA'], (240, 230, 220)), ('OCKER', OC, (110, 74, 54)), ('ZIEGEL', T['ZIEGEL'], (230, 222, 206)), ('HELL', T['HELLZIEGEL'], (236, 230, 216)), ('KLINKER', KL, (70, 64, 66))]
for i, (n, w_, fe) in enumerate(FASS): fassade(n, w_, fe, i % 4 * 64, 96 + i // 4 * 64, **(dict(fb=12, fh=10, ax=16, ay=20, x0=2, y0=7) if n == 'KLINKER' else dict(sims=(206, 196, 176))))
bild('F_BLECH', lambda x, y: mal(T['WELLBLECH'](x % 32, y % 32), .92), 32, 32, 2, 128, 160); bild('F_BIBER', T['BIBER'], 32, 32, 2, 160, 160); bild('F_SCHIEFER', T['SCHIEFER'], 32, 32, 2, 192, 160); bild('F_STROH', X.bretter((206, 166, 92), True, 4), 32, 32, 2, 224, 160)
bild('F_HOLZ', X.bretter((150, 112, 78), True), 32, 32, 2, 128, 192); bild('F_CONTAINER', lambda x, y: mal((206, 206, 206), (.6 if y in (0, 1, 30, 31) else .8 + .25 * (x % 4 < 2))), 32, 32, 2, 160, 192); bild('F_KALK', lambda x, y: mal(W_(x, y), .97), 32, 32, 2, 192, 192); bild('F_BETON', T['BETON'], 32, 32, 2, 224, 192)

# --- Bilder der Umgebung ---------------------------------------------------------------------------
def tanne(x, y):
    if y > 57: return (84, 58, 44) if 29 <= x < 35 else None
    r = random.Random(x * 71 + y * 131).random(); stufe = (y + 2) % 11; b = 2 + (y * .36) * (.55 + stufe / 20); d = abs(x - 31.5)
    if d > b - r * 2.5 or y < 2: return None
    return mal((52, 92, 66), .6 + .5 * (x < 32) + .3 * (stufe / 11) + r * .2 - .2 * (d / b))
def laub(x, y, saat=4):
    global _baum
    v = _baum[y][x]; return None if not v else (96, 70, 50) if v == 1 else (66, 48, 40) if v == 2 else misch((44, 84, 42), (168, 196, 92), (v - 3) / 6)
_baum = G.baum()
def palme(x, y):
    m = 31 + 7 * math.sin((63 - y) / 63 * 1.4)
    if y > 16 and abs(x - m) < 2 + (y > 58): return mal((170, 134, 92), (1.1 if x < m else .74) * (.8 if y % 4 == 0 else 1))
    k = 31 + 7 * math.sin(48 / 63 * 1.4)
    for i in range(9):
        a = math.pi * (i / 8) * 1.12 - .19; l = 26 - 3 * (i % 2)
        for s in range(0, 27):
            if s > l: break
            px, py = k + math.cos(a) * s, 15 - math.sin(a) * s * .62 + (s / 10) ** 2 * 2.0
            if abs(x - px) < 1.2 and 0 <= y - py < 5.5 - s * .14: return mal((66, 134, 74), 1.25 if y - py < 1.5 else .75 + .3 * ((x + y) % 2))
    return (124, 78, 48) if math.hypot(x - k, y - 18) < 3 else None
def schirm(x, y):                                                  # Sonnenschirm und Marktstand
    d = abs(x - 31.5)
    if y < 26:
        if d < 30 * math.sqrt(max(0, 1 - ((26 - y) / 22) ** 2)) and y > 3: return mal((214, 66, 56) if int((math.asin(klemm((x - 31.5) / 31, -1, 1)) + 2) * 3.2) % 2 else (246, 240, 226), 1.05 - (y / 60))
    elif y < 29 and d < 30: return (120, 44, 44) if x % 6 < 3 else (190, 182, 168)
    return (190, 178, 160) if d < 1.6 else (60, 56, 66) if y > 60 and d < 8 else None
def boot(x, y):
    if y > 46:
        b = 27 - (y - 47) * .9; d = abs(x - 31.5); return None if d > b or y > 58 else (244, 240, 230) if y < 50 else (40, 84, 128) if y < 54 else (170, 62, 52)
    if 30 <= x < 32: return (150, 120, 88)
    if y > 4 and y < 45 and x >= 33 and x < 33 + (y - 4) * .55: return mal((250, 248, 240), 1 - (x - 33) * .012)
    if y > 10 and y < 45 and x < 29 and x > 29 - (y - 10) * .5: return mal((228, 226, 222), .95)
def kran(x, y):                                                    # 64x128: Hafenkran
    s = (212, 150, 52); d = (150, 96, 40)
    if 22 <= y <= 30 and x < 62: return s if y in (22, 30) or (x + (y - 22)) % 8 == 0 or (x - (y - 22)) % 8 == 0 else None
    if y < 22 and (abs((y - 2) * 1.15 - (x - 40)) < 1 or abs((y - 2) * 1.9 - (40 - x)) < 1.1): return d
    if 30 < y < 60 and x in (8, 9): return (60, 56, 62)
    if 60 <= y < 70 and 4 <= x < 14: return (120, 60, 52) if y > 61 else (60, 56, 62)
    if 30 < y < 44 and 38 <= x < 56: return (236, 230, 214) if 34 < y < 40 and 40 <= x < 48 else s
    if y >= 44:
        for q in (34, 58):
            if q - 1 <= x <= q + 2: return s if x < q + 1 else d
        if y in (44, 45, 84, 85): return s if 34 <= x <= 59 else None
        if 34 < x < 60 and (abs((y - 46) * .62 - (x - 35)) < .9 or abs((y - 86) * .55 - (59 - x)) < .9): return d
def grabstein(x, y):                                               # 32x32
    d = abs(x - 15.5)
    if d < 8 and y > 6 + d * d * .09 and y < 30: return mal((150, 148, 156), 1.1 if d > 6.6 and x < 16 else .62 if (y in (14, 17) and d < 5) else .9)
    return (84, 110, 66) if y > 27 and d < 11 else None
def fass(x, y): return None if abs(x - 15.5) > 9 or y < 6 else mal((196, 84, 50) if y > 9 else (120, 60, 48), (1.2 if 9 < x < 13 else .7 if x > 20 else 1) * (.7 if y in (14, 22) else 1))
def glocke(x, y):
    d = abs(x - 15.5); b = 4 + 4.5 * (y / 22) ** 1.6 if y < 24 else 11.5
    if y < 3: return (110, 80, 40) if d < 3 else None
    if y > 27: return (90, 64, 36) if d < 3 and y < 31 else None
    return None if d > b else mal((226, 172, 72), (1.35 if 8 < x < 13 else .62 if x > 21 else .95) * (.7 if y in (8, 20, 24) else 1))
def segel(x, y): return None
def busch(x, y): v = _baum[max(0, y * 2 - 16)][x * 2] if y * 2 - 16 < 48 else 0; return None if v < 3 else misch((50, 84, 44), (150, 180, 90), (v - 3) / 6)
def mast(x, y):                                                    # 16x64 Laterne, altes Bild
    return {0: None, 1: (104, 100, 112), 2: (58, 54, 68), 10: (255, 232, 170)}[G_l[y][x]]
G_l = [[{0: 0, 1: 1, 2: 2, 10: 10}[v] for v in z] for z in G.lampe()]
SPR = [('LAUB', laub, 64, 64, 0, 0), ('TANNE', tanne, 64, 64, 64, 0), ('PALME', palme, 64, 64, 128, 0), ('SCHIRM', schirm, 64, 64, 192, 0), ('BOOT', boot, 64, 64, 0, 64), ('KRAN', kran, 64, 128, 64, 64), ('GRAB', grabstein, 32, 32, 128, 64), ('FASS', fass, 32, 32, 160, 64), ('GLOCKE', glocke, 32, 32, 192, 64), ('BUSCH', busch, 32, 32, 224, 64), ('LAMPE', mast, 16, 64, 128, 96)]
for n, f, w_, h_, u, v in SPR: bild('S_' + n, f, w_, h_, 3, u, v)

# --- Horizonte 256x64: 0 leer. Eintraege 14, 15: Lichter ---------------------------------------------
def leer64(): return [[0] * 256 for _ in range(64)]
def welle(saat, *teile):                                           # Summe von Wellen, 256 rundum
    r = random.Random(saat); w = [(n, h, r.random() * math.tau) for n, h in teile]; return lambda x: sum(h * math.sin(x * math.tau * n / 256 + p) for n, h, p in w)
def berg(t, y0, f, farbe):
    for x in range(256):
        for y in range(max(0, int(y0 - f(x))), 64): t[y][x] = farbe
def haus_h(t, x0, w, h, c, giebel=0, licht=.2, r=random, li=14, dach=None):
    for x in range(x0, x0 + w):
        for y in range(64 - h, 64): t[y][x % 256] = c
        if giebel:
            for y in range(int(64 - h - giebel * (1 - abs(x - x0 - (w - 1) / 2) / (w / 2))), 64 - h): t[y][x % 256] = dach or c
    for y in range(64 - h + 3, 61, 4):
        for x in range(x0 + 2, x0 + w - 2, 3):
            if r.random() < licht:
                for j in (0, 1): t[y + j][x % 256] = li + (r.random() < .4)
def h_stadt(): return G.stadt()
def h_meer():
    t = leer64(); berg(t, 52, welle(1, (2, 5), (3, 4), (7, 1.5)), 1); berg(t, 57, welle(9, (1, 6), (5, 2)), 2)
    for y in range(56, 64):
        for x in range(256): t[y][x] = 4 if (x * 3 + y * 7 + (x * y) % 5) % 11 < 2 else 3 if y > 56 else 5
    for x0 in (40, 150, 214):
        for i in range(9):
            for x in range(x0, x0 + 1 + i // 2): t[46 + i][x] = 6
        for x in range(x0 - 4, x0 + 7): t[56][x] = 7
    return t
def h_berge():
    t = leer64(); berg(t, 34, welle(3, (3, 9), (5, 6), (11, 3)), 1)
    for x in range(256):
        y = next(y for y in range(64) if t[y][x])
        if y < 27:
            for q in range(y, min(27, y + 5 + x % 3)): t[q][x] = 6
    berg(t, 46, welle(5, (2, 5), (4, 4), (9, 1.5)), 2); berg(t, 56, welle(7, (3, 3), (5, 3)), 3); r = random.Random(3)
    for i in range(90):
        x0 = r.randrange(256); y0 = 57 - r.randrange(5)
        for j in range(7):
            for x in range(x0 - j // 2, x0 + j // 2 + 1): t[min(63, y0 - 7 + j)][x % 256] = 4 if j < 5 else 5
    return t
def h_fabrik():
    t = leer64(); r = random.Random(6)
    for x0 in range(0, 256, 32):
        h = r.randrange(16, 26)
        for x in range(x0, x0 + 27):
            for y in range(64 - h + (x - x0) % 9, 64): t[y][x] = 1
    for x0, h, w in ((14, 58, 6), (60, 48, 5), (71, 52, 5), (128, 60, 6), (182, 50, 5), (236, 55, 6)):
        for y in range(64 - h, 64):
            b = w * (.7 + .3 * (y - 64 + h) / h)
            for x in range(int(x0 - b / 2), int(x0 + b / 2 + 1)): t[y][x % 256] = 6 if 3 < y - 64 + h < 8 else 2
    for x0 in (98, 206):
        for x in range(x0, x0 + 26):
            for y in range(28, 64): t[y][x] = 3 if (x - x0) % 6 in (0, 1) or y % 9 == 0 else 1
    for x0 in range(5, 256, 21): haus_h(t, x0, 15, r.randrange(8, 15), 4, licht=.3, r=r)
    return t
def h_hafen():
    t = leer64(); r = random.Random(12)
    for x in range(256):
        for y in range(57, 64): t[y][x] = 3 if (x + y * 5) % 9 else 4
    for x0, w, h in ((8, 70, 10), (128, 84, 13)):                    # Schiffe
        for y in range(57 - h, 58):
            for x in range(x0 + (57 - y) // 3, x0 + w + (y - 57 + h) // 3): t[y][x % 256] = 2 if y > 54 else 1
        for i in range(0, w - 26, 9):
            for j in range(r.randrange(1, 4)):
                for y in range(57 - h - 4 * j - 4, 57 - h - 4 * j):
                    for x in range(x0 + 5 + i, x0 + 13 + i): t[y][x % 256] = 6 + (i // 9 + j) % 3
        for y in range(57 - h - 14, 57 - h):
            for x in range(x0 + w - 14, x0 + w - 4): t[y][x % 256] = 6 if y % 4 else 14
    for x0 in (92, 112, 228, 246):                                    # Kraene
        for y in range(12, 64):
            for x in (x0, x0 + 11): t[y][x % 256] = 5
        for x in range(x0 - 16, x0 + 18): t[24][x % 256] = t[25][x % 256] = 5
        for i in range(17): t[24 - int(i * .7)][(x0 - 16 + i) % 256] = 5; t[12 + int(i * .7)][(x0 + i) % 256] = 5
    return t
def h_dorf():
    t = leer64(); berg(t, 40, welle(4, (2, 8), (3, 5)), 1); berg(t, 52, welle(8, (3, 4), (4, 3)), 2); r = random.Random(14)
    for x0 in range(4, 250, 23): haus_h(t, x0 + r.randrange(6), r.randrange(11, 16), r.randrange(8, 12), 4, giebel=8, licht=.35, r=r, dach=5)
    for i in range(60):
        x0, q = r.randrange(256), r.randrange(3, 6)
        for y in range(-q, q):
            for x in range(-q, q):
                if x * x + y * y < q * q and 60 + y < 64: t[60 + y][(x0 + x) % 256] = 3
    return t
def h_allee():
    t = leer64(); r = random.Random(17)
    for x0, w, h in ((20, 14, 34), (38, 12, 26), (118, 18, 40), (140, 12, 28), (200, 16, 32)): haus_h(t, x0, w, h, 1, licht=.45, r=r)
    for ebene, n, q0, y0 in ((2, 60, 9, 56), (3, 70, 7, 61)):
        for i in range(n):
            x0, q = int(i * 256 / n) + r.randrange(4), r.randrange(q0 - 3, q0 + 1)
            for y in range(-q, 64):
                for x in range(-q, q):
                    if y0 + y < 64 and (x * x + y * y < q * q or (y > 0 and abs(x) < q - 1)): t[y0 + y][(x0 + x) % 256] = ebene + (x + y < -q // 2) * 2
    return t
def h_altstadt():
    t = leer64(); r = random.Random(21)
    for ebene, n, h0, h1 in ((1, 13, 28, 42), (2, 14, 16, 27), (3, 16, 8, 14)):
        for k in range(n): haus_h(t, int(k * 256 / n), int(256 / n) - (k % 3), r.randrange(h0, h1), ebene, giebel=r.choice((7, 10, 13)), licht=(.10, .2, .28)[ebene - 1], r=r)
    for x0, h in ((52, 58), (170, 52)):
        for y in range(64 - h, 64):
            b = 1 + max(0, (y - 64 + h)) * .22 if y < 64 - h + 22 else 6
            for x in range(int(x0 - b), int(x0 + b)): t[y][x] = 2
    return t
HORI = [('STADT', h_stadt), ('MEER', h_meer), ('BERGE', h_berge), ('FABRIK', h_fabrik), ('HAFEN', h_hafen), ('DORF', h_dorf), ('ALLEE', h_allee), ('ALTSTADT', h_altstadt)]
HF = dict(STADT=[(118, 74, 88), (84, 52, 72), (52, 34, 52), (250, 190, 110), (240, 170, 86), (255, 206, 120)], MEER=[(150, 172, 190), (112, 146, 156), (74, 136, 166), (150, 196, 210), (190, 220, 228), (252, 252, 250), (120, 60, 50)],
 BERGE=[(150, 172, 200), (112, 146, 150), (92, 130, 96), (58, 94, 70), (44, 74, 58), (238, 244, 250)], FABRIK=[(112, 74, 84), (88, 54, 66), (72, 46, 60), (54, 36, 50), (0, 0, 0), (206, 180, 170)], HAFEN=[(92, 60, 76), (150, 58, 56), (70, 84, 116), (120, 126, 150), (54, 40, 58), (176, 84, 56), (66, 104, 138), (190, 160, 80), (222, 200, 186)],
 DORF=[(126, 112, 146), (88, 92, 104), (52, 70, 62), (196, 168, 156), (120, 60, 62)], ALLEE=[(170, 192, 210), (92, 136, 84), (64, 108, 66), (120, 164, 98), (92, 138, 80)], ALTSTADT=[(118, 126, 142), (84, 90, 108), (56, 60, 78)])
for i, (n, f) in enumerate(HORI):
    t = f(); c = HF[n]; c = c + [(0, 0, 0)] * (13 - len(c))
    if n == 'STADT': t = [[{4: 14, 5: 15, 6: 14}.get(v, v) for v in z] for z in t]
    zahlenbild('H_' + n, t, c + [(196, 200, 206), (150, 160, 176)], i // 4, 0, i % 4 * 64)

# --- alles zusammenlegen -------------------------------------------------------------------------------
teile = []                                                        # (x, y, w, h, Worte)
def auf(x, y, w, h, d): assert len(d) == w * h and w % 2 == 0 and x + w <= 1024 and y + h <= 512, (x, y, w, h, len(d)); teile.append((x, y, w, h, d))
P4 = G.pack4
auf(320, 256, 64, 256, P4(fern))
for i, s in enumerate(nah): auf(384 + 64 * i, 256, 64, 256, P4(s))
for i, s in enumerate(umw): auf(640 + 64 * i, 256, 64, 256, P4(s)) if any(any(z) for z in s) else None
ku = G.kugel(); dinge = [z + [0] * 64 for z in G.nebeneinander(G.vernagelt(), G.blind())] + G.neu(96, 48, 0); kl = ku + G.ladung() + G.neu(16, 32, 0)
auf(320, 64, 64, 64, P4(G.nebeneinander(G.baum(), G.schein(), G.lampe(), kl, dinge))); auf(320, 128, 64, 64, P4(G.wolkenband()))
w = [G.wolke(s) for s in (1, 2, 3, 6)]; auf(448, 0, 64, 160, G.pack8(G.nebeneinander(w[0], w[1]) + G.nebeneinander(w[2], w[3]) + G.nebeneinander(*(G.halb(t) for t in w))))
s = []
for t in G.TINT:
    for a in range(16): s += G.staubpalette(a, *t) if t else G.feuerpalette(a)
auf(640, 32, 256, 48, s[:48 * 256]); auf(640, 96, 256, 16, s[48 * 256:])
# Wasserstaub und Mehlstaub: gleiche Wolke, andere Farbe, zwei weitere Saetze rechts daneben
f16 = lambda l, stp=(): G.farben16(l, stp)
sch = [0] + [0x8000 | f15((i * 5.6, i * 5.0, i * 3.5)) for i in range(1, 16)]; wo = [0] + [0x8000 | f15((i * 9.5, i * 4.6, i * 2.6)) for i in range(1, 16)]
sn = [0] + [0x8000 | f15((i * 11, i * 7.4, i * 3.6)) for i in range(1, 16)]
ku_ = f16([None] + [(18 + i * 9, 18 + i * 9, 24 + i * 9) for i in range(14)]); la = f16([None, (60, 30, 24), (90, 40, 30), (196, 60, 44), (166, 46, 36), (36, 34, 40), (255, 90, 60)]); kn = [0] + [0x8000 | f15((60 + i, 50 + i, 40 + i)) for i in range(15)]
import re
bh = Path(sys.argv[1]).with_name('bilder.h').read_text()
for n, x, y, w_, h_ in (('b_schrift2', 512, 0, 32, 256), ('b_seite2', 576, 0, 64, 144), ('p_anzeige', 640, 84, 112, 1)): auf(x, y, w_, h_, [int(v) for v in re.search(n + r'\[\d+\][^{]*\{([\d,]*)\}', bh)[1].split(',')])
auf(640, 80, 128, 1, sch + wo + [0] * 32 + sn + ku_ + la + kn); auf(640, 81, 256, 2, G.lastpaletten())
ruhe = Path(sys.argv[1]).read_bytes(); ruhe += b'\0' * (-len(ruhe) % 768); zeilen = len(ruhe) // 768
zw = max(0, zeilen - 144); print(f'Ruhezustaende: {len(ruhe)} Byte, {zeilen - zw} von 144 und {zw} von 85 Zeilen'); assert zw <= 85, zeilen
rw = list(struct.unpack(f'<{len(ruhe) // 2}H', ruhe)); auf(640, 112, 384, zeilen - zw, rw[:(zeilen - zw) * 384])
if zw: auf(896, 256, 128, zw * 3, rw[(zeilen - zw) * 384:])          # zweites Lager: jede Zeile liegt dort als drei Zeilen zu 128 Worten
roh = struct.pack('<I', len(teile)) + b''.join(struct.pack('<4H', *t[:4]) for t in teile) + b''.join(struct.pack(f'<{len(t[4])}H', *t[4]) for t in teile)
Path(sys.argv[2]).write_bytes(roh)
fd = lambda n, typ, w: f"static const {typ} {n}[{len(w)}] __attribute__((aligned(4), unused)) = {{{','.join(map(str, w))}}};\n"
aus = '/* Erzeugt von kleid.py. Nicht von Hand aendern. */\n#include <stdint.h>\nenum { ' + ', '.join(f'W_{n}' for n, _ in WAND) + ', ' + ', '.join(f'W_{n}' for n, _, _ in LEUCHT) + f', W_ANZAHL, W_LEUCHT = {NW} }};\n'
al = [0] * len(art_bild)
for i, (n, b, _) in enumerate(LEUCHT): al[[k for k, _ in WAND].index(b)] = NW + i
Path(sys.argv[3]).with_name('last_pal.h').write_text('/* Erzeugt von kleid.py */\n' + '#include <stdint.h>\n' + f"static const uint16_t p_last[512] = {{{','.join(map(str, G.lastpaletten()))}}};\n")
aus += 'enum { ' + ', '.join(n + '_' for n in UN) + ', U_ANZAHL };\n' + fd('art_bild', 'uint8_t', art_bild) + fd('art_licht', 'uint8_t', al)
aus += '#ifdef KLEID_PALETTEN\n' + fd('p_wand', 'uint16_t', sum(WPAL, [])) + fd('p_leuchtmaske', 'uint16_t', maske) + fd('p_umwelt', 'uint16_t', sum(UP, [])) + fd('p_wolke', 'uint16_t', wo) + '#endif\n'
aus += 'enum { SW_' + ', SW_'.join(f'{n} = {u | v << 8 | (w_ - 1) << 16 | (h_ // 8) << 24}' for n, _, w_, h_, u, v in SPR) + ' };\n'
Path(sys.argv[3]).write_text(aus); print(f'{NW} Texturen, {len(LEUCHT)} mit Licht, {len(UP)} Paletten der Umgebung, {len(roh)} Byte fuer das VRAM')
if len(sys.argv) > 4:
    F = lambda v: ((v & 31) * 8, (v >> 5 & 31) * 8, (v >> 10 & 31) * 8) if v else (60, 0, 60)
    B = [[(24, 24, 30)] * 1040 for _ in range(1200)]
    for i in range(len(art_bild)):
        p = list(WPAL[i]); k = art_bild[i]
        for y in range(64):
            for x in range(64):
                st = x // 32 * 0
                B[i // 16 * 65 + y][i % 16 * 65 + x] = F(p[nah[k >> 4][(k >> 2 & 3) * 64 + y][k % 4 * 64 + x]])
    y0 = 270
    for i in range(len(BODEN)):
        for y in range(32):
            for x in range(32): B[y0 + y][i * 34 + x] = F(UP[i][umw[2][i // 8 * 32 + y][i % 8 * 32 + x]])
    y0 = 310; zu = {n: i for i, n in enumerate(UN)}
    for i, (n, *_) in enumerate(FASS):
        for y in range(64):
            for x in range(64): B[y0 + y][i * 68 + x] = F(UP[zu['F_' + n]][umw[2][96 + i // 4 * 64 + y][i % 4 * 64 + x]])
    for i, n in enumerate(('F_BLECH', 'F_BIBER', 'F_SCHIEFER', 'F_STROH', 'F_HOLZ', 'F_CONTAINER', 'F_KALK', 'F_BETON')):
        for y in range(32):
            for x in range(32): B[y0 + y][420 + i * 34 + x] = F(UP[zu[n]][umw[2][160 + i // 4 * 32 + y][128 + i % 4 * 32 + x]])
    y0 = 380; x0 = 0
    for n, _, w_, h_, u, v in SPR:
        for y in range(h_):
            for x in range(w_): B[y0 + y][x0 + x] = F(UP[zu['S_' + n]][umw[3][v + y][u + x]])
        x0 += w_ + 4
    for i, (n, _) in enumerate(HORI):
        for y in range(64):
            for x in range(256): B[515 + i // 4 * 68 + y][i % 4 * 260 + x] = F(UP[zu['H_' + n]][umw[i // 4][i % 4 * 64 + y][x]])
    B = B[:655]; roh = b''.join(b'\0' + bytes(v for c in z for v in c) for z in B); t = lambda n, d: struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
    open(sys.argv[4], 'wb').write(b'\x89PNG\r\n\x1a\n' + t(b'IHDR', struct.pack('>2I5B', 1040, len(B), 8, 2, 0, 0, 0)) + t(b'IDAT', zlib.compress(roh)) + t(b'IEND', b''))
