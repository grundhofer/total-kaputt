#!/usr/bin/env python3
"""Erzeugt alle Bilder, Paletten als C-Feld. Aufruf: grafik.py AUSGABE.h [VORSCHAU.png]
Kein fremdes Bildmaterial. Gleicher Startwert, gleiche Ausgabe.

Eintraege einer 16-Farben-Kachel: 0 durchsichtig, 1/2 Flaeche, 3 oben, 4 unten, 5 links, 6 rechts,
7/8 Fuge, 9-12 Risse Stufe 1-4, 13-15 Ausbruch. Die Palette je Richtung macht daraus Relief und Schaden."""
import math, random, struct, sys, zlib
R = random.Random(11)
klemm = lambda v, a=0, b=255: a if v < a else b if v > b else v

def f15(c):
    r, g, b = (int(klemm(v)) for v in c)
    return (r >> 3) | (g >> 3) << 5 | (b >> 3) << 10 or 1        # nie 0, das waere durchsichtig

# --- Kacheln ---------------------------------------------------------------
def neu(w, h=None, v=1): return [[v] * w for _ in range(h or w)]
def koernen(t, p):
    for r in t:
        for i, v in enumerate(r):
            if v == 1 and R.random() < p: r[i] = 2

def ziegel32():                                                   # 2x2 Bloecke am Stueck, kachelbar
    t = neu(32, 32, 7); r = random.Random(5)
    for reihe in range(8):
        v = 4 if reihe % 2 else 0
        for k in range(4):
            x0 = k * 8 + v; ton = 2 if r.random() < .42 else 1
            for y in range(3):
                for x in range(7):
                    p = 3 if y == 0 else 5 if x == 0 else ton
                    if y == 2 and r.random() < .22: p = 4
                    if r.random() < .05: p = 3 - ton if ton < 3 else ton
                    t[reihe * 4 + y][(x0 + x) % 32] = p
    for y in range(32):
        for x in range(32):
            if t[y][x] == 7 and (x * 7 + y * 3) % 5 == 0: t[y][x] = 8
    return t

def tapete(alt):
    t = neu(16); koernen(t, .12)
    for y in range(16):
        for x in range(16):
            if alt:
                if x % 8 == 0: t[y][x] = 8
                if x % 8 == 4 and y % 4 < 2: t[y][x] = 7
            else:
                a, b = x % 8 - 3.5, y % 8 - 3.5
                if abs(a) + abs(b) < 1.6: t[y][x] = 8
                elif 3 < abs(a) + abs(b) < 3.9 and (x + y) % 2: t[y][x] = 7
    return t

def bretter():
    t = neu(16)
    for y in range(16):
        for x in range(16):
            q = y % 4; b = y // 4
            t[y][x] = 7 if q == 3 else 3 if q == 0 else 2 if (x * 3 + b * 5 + q) % 9 < 3 else 1
            if x == (b * 5 + 3) % 16 and q < 3: t[y][x] = 7
    return t

def balken():
    t = neu(16)
    for y in range(16):
        for x in range(16):
            q = y % 8
            t[y][x] = 7 if q == 7 else 3 if q == 0 else 4 if q == 6 else 2 if (x + (y * 5) % 7) % 6 < 3 and q in (2, 4) else 1
    return t

def schindel():
    t = neu(16)
    for y in range(16):
        for x in range(16):
            r = y // 4; xx = (x + (2 if r % 2 else 0)) % 4; q = y % 4
            t[y][x] = 7 if q == 3 or (xx == 3 and q) else 3 if q == 0 else 1 if (r + (x + (2 if r % 2 else 0)) // 4 * 3) % 4 < 2 else 2
    return t

def beton():
    t = neu(16); koernen(t, .3)
    for i in range(16): t[0][i] = 3; t[15][i] = 4; t[i][0] = 5; t[i][15] = 7
    for x, y in ((3, 4), (12, 4), (3, 11), (12, 11)): t[y][x] = 7
    return t

def fenster():
    t = neu(16)
    for y in range(16):
        for x in range(16):
            if x < 2 or y < 2 or x > 14 or y > 14: t[y][x] = 3 if y < 1 else 1 if x < 2 or y < 2 else 4     # Rahmen, zwei Texel breit
            else: t[y][x] = 8 if 9 < x + y < 15 or x + y == 17 else 7
    return t

def bruch(art):
    t = neu(16, 16, 2)
    if art == 'H':
        for y in range(16):
            for x in range(16): t[y][x] = (1, 2, 3, 1, 4, 2, 7, 1)[(x * 5 + (y // 3) * (x % 3) + x * x) % 8]
        for _ in range(9):
            x, y = R.randrange(16), R.randrange(16)
            for i in range(R.randrange(3, 7)): t[(y + i) % 16][x] = 3
        return t
    for _ in range(26):
        x, y, w, h = R.randrange(16), R.randrange(16), R.choice((3, 4, 5)), R.choice((2, 3, 3))
        for j in range(h):
            for i in range(w): t[(y + j) % 16][(x + i) % 16] = 3 if j == 0 else 5 if i == 0 else 4 if j == h - 1 else 1 if R.random() < .7 else 8
    if art == 'B':
        for k in (3, 11):
            for y in range(16): t[y][k] = 8 if y % 2 else 7; t[y][k + 1] = 7
    return t

def putz():
    t = neu(16); koernen(t, .16)
    for _ in range(7): t[R.randrange(16)][R.randrange(16)] = R.choice((3, 4))
    return t

def sockel():
    t = neu(16)
    for y in range(16):
        for x in range(16):
            q = y % 8; xx = (x + (4 if y >= 8 else 0)) % 16
            t[y][x] = 7 if q == 7 or xx == 15 else 3 if q == 0 else 5 if xx == 0 else 4 if q == 6 else 1 if R.random() < .7 else 2
    return t

def risse(t, saat, nur=(1, 2, 3, 4, 5, 6, 7, 8)):
    """Aeste laufen ueber den Rand und kommen gegenueber herein: Risse schliessen von Block zu Block an."""
    r = random.Random(saat); n = len(t); q = n / 16
    for gx in range(n // 16):
        for gy in range(n // 16):
            x, y = gx * 16 + 5 + 6 * r.random(), gy * 16 + 5 + 6 * r.random(); a0 = r.random() * 6.28
            for st in range(4):
                for k in range(2 if st else 3):
                    a = a0 + (st * 2.1 + k * 2.2); px, py = x, y
                    for i in range(8 + 4 * st):
                        a += r.uniform(-.34, .34); px += math.cos(a); py += math.sin(a)
                        ix, iy = int(px) % n, int(py) % n
                        if t[iy][ix] < 9 and t[iy][ix] in nur: t[iy][ix] = 9 + st
            for i in range(3):
                bx, by, rad = x + r.uniform(-4, 4), y + r.uniform(-4, 4), 4.2 - i * .6
                for yy in range(int(by - 6), int(by + 7)):
                    for xx in range(int(bx - 6), int(bx + 7)):
                        w = math.atan2(yy - by, xx - bx)
                        if math.hypot(xx - bx, yy - by) < rad * (1 + .35 * math.sin(4 * w + i * 2)):
                            v = t[yy % n][xx % n]
                            if v < 9 and v in nur: t[yy % n][xx % n] = 13 + i
    return t

def vernagelt():                                                  # Bretter vor einer dunklen Oeffnung: 1/2 Holz, 3 oben, 4 unten, 7 Oeffnung, 8 Nagel
    t = neu(16, 16, 7)
    for y0, steig, h in ((1, .10, 4), (6, -.14, 4), (11, .07, 4)):
        for x in range(16):
            y = y0 + (x - 7.5) * steig
            for j in range(h):
                yy = int(round(y + j))
                if 0 <= yy < 16: t[yy][x] = 3 if j == 0 else 4 if j == h - 1 else 2 if (x * 5 + yy * 3 + y0) % 7 < 2 else 1
        for x in (1, 14): t[int(round(y0 + (x - 7.5) * steig + 1))][x] = 8
    return t
def blind():                                                      # dunkles Fenster in der Wand des Nachbarn, ein Block gross
    t = neu(16)
    for y in range(16):
        for x in range(16):
            if 3 <= x <= 12 and 2 <= y <= 13: t[y][x] = 3 if y == 2 else 4 if y == 13 or x in (7, 8) and y != 2 else 8 if 9 < x + y < 13 else 7
            elif 2 <= x <= 13 and y == 14: t[y][x] = 3
            elif t[y][x] == 1 and (x * 5 + y * 7) % 11 < 3: t[y][x] = 2
    return t

BILD = 'Z0 Z1 Z2 Z3 TA DI BA SD BE FE XZ XH XB PU TB SO'.split()
def kacheln():
    z = risse(ziegel32(), 21)
    aus = [[r[(i % 2) * 16:(i % 2) * 16 + 16] for r in z[(i // 2) * 16:(i // 2) * 16 + 16]] for i in range(4)]
    glas = (7, 8)
    for i, (t, nur) in enumerate(((tapete(0), None), (bretter(), None), (balken(), None), (schindel(), None), (beton(), None), (fenster(), glas),
                                  (bruch('Z'), None), (bruch('H'), None), (bruch('B'), None), (putz(), None), (tapete(1), None), (sockel(), None))):
        aus.append(risse(t, 40 + i, nur) if nur else risse(t, 40 + i))
    return aus

# Palettenarten: Name -> (Bild, Flaeche, Fuge). Kacheln rund 60 % hell, damit Sonne sie ueberstrahlen kann.
ART = [('ZIEGEL', 0, (136, 80, 62), (112, 88, 78)), ('TAPETE', 4, (172, 162, 122), (190, 168, 112)), ('DIELE', 5, (150, 104, 62), (66, 42, 28)),
       ('BALKEN', 6, (122, 88, 58), (62, 44, 32)), ('SCHINDEL', 7, (104, 60, 56), (48, 28, 32)), ('BETON', 8, (138, 136, 132), (100, 98, 96)),
       ('FENSTER', 9, (176, 172, 164), (54, 74, 104)), ('BRUCHZ', 10, (156, 92, 66), (112, 84, 72)), ('BRUCHH', 11, (186, 140, 84), (92, 58, 34)),
       ('BRUCHB', 12, (146, 142, 134), (118, 68, 44)), ('PUTZ', 13, (164, 148, 114), (138, 122, 94)), ('TAPETEB', 14, (164, 130, 104), (138, 84, 70)),
       ('SOCKEL', 15, (124, 116, 112), (66, 60, 62)), ('GESIMS', 8, (138, 122, 102), (100, 84, 72)), ('SCHIEFER', 7, (78, 84, 104), (38, 40, 54)),
       ('LICHTFENSTER', 9, (180, 168, 150), (214, 150, 62)), ('BODENP', 0, (118, 112, 110), (64, 58, 60)), ('BODENG', 0, (84, 92, 52), (58, 68, 38)), ('BODENS', 0, (74, 72, 78), (58, 56, 62)),
       ('BRETTER', 16, (158, 122, 80), (30, 26, 34)), ('BLIND', 17, (164, 148, 114), (44, 54, 76))]
# Richtungen -x,+x,-z,+z,unten,oben: Kachel nach rechts und nach unten im Raster
def nahbild(t, saat, fenster=0):
    """Dieselbe Kachel doppelt so fein, fuer die Nahsicht: Kanten nachgezogen (Scale2x), dann schmale Fasen, Korn, Gruben, duenne Risse."""
    n = len(t); g = lambda x, y: t[y % n][x % n]; r = random.Random(saat); a = neu(2 * n)
    for y in range(n):
        for x in range(n):
            p, o, re, un, li = g(x, y), g(x, y - 1), g(x + 1, y), g(x, y + 1), g(x - 1, y); q = [p] * 4
            if o != un and li != re: q = [li if li == o else p, re if o == re else p, li if li == un else p, re if un == re else p]
            a[2 * y][2 * x:2 * x + 2] = q[:2]; a[2 * y + 1][2 * x:2 * x + 2] = q[2:]
    if fenster: return a
    b = [z[:] for z in a]; h = lambda x, y: a[y % (2 * n)][x % (2 * n)]
    for y in range(2 * n):
        for x in range(2 * n):
            v = a[y][x]; w = v
            if v == 3 and h(x, y - 1) == 3 or v == 4 and h(x, y + 1) == 4: w = 1 if r.random() < .8 else 2
            elif v == 5 and h(x - 1, y) == 5: w = 1 if r.random() < .8 else 2
            elif v in (1, 2) and r.random() < .08: w = 3 - v
            elif v in (7, 8) and r.random() < .22: w = 15 - v
            elif 9 <= v <= 12 and h(x + 1, y) < 9 and r.random() < .75: w = h(x + 1, y)
            elif 9 <= v <= 12 and h(x, y + 1) < 9 and r.random() < .55: w = h(x, y + 1)
            b[y][x] = w
    for _ in range(n * n // 40):                                    # Gruben: oben Schatten, unten Licht
        x, y = r.randrange(2 * n), r.randrange(2 * n); k = [((x + i) % (2 * n), (y + j) % (2 * n)) for j in range(2) for i in range(2)]
        if all(b[v][u] in (1, 2) for u, v in k): b[k[0][1]][k[0][0]] = b[k[1][1]][k[1][0]] = 4; b[k[3][1]][k[3][0]] = 3
    return b

RE = [(0, 0, -1), (0, 0, 1), (1, 0, 0), (-1, 0, 0), (1, 0, 0), (1, 0, 0)]; UN = [(0, -1, 0)] * 4 + [(0, 0, 1), (0, 0, -1)]
SONNE = (-.67, .67, -.33)

def palette(art, d, st):
    name, _, a, fu = ART[art]; m = lambda c, f: tuple(v * f for v in c)
    r = sum(x * y for x, y in zip(RE[d], SONNE)); u = -sum(x * y for x, y in zip(UN[d], SONNE))
    if d == 4: u = .3
    fe = 'FENSTER' in name; st_ = .30 if name in ('TAPETE', 'TAPETEB', 'PUTZ') else .32
    p = [0, f15(a), f15(m(a, .91)), f15(m(a, 1 + st_ * u)), f15(m(a, 1 - .5 * u)), f15(m(a, 1 - .4 * r)), f15(m(a, 1 + .4 * r)), f15(fu)]
    p.append(f15((110, 116, 134)) if name == 'FENSTER' else f15((240, 196, 110)) if fe else f15(m(fu, 1.18)))
    for i in range(4):
        if fe: p.append(f15((214, 226, 232)) if i < st else p[7 + (i & 1)])
        else: p.append(f15(m(a, .20 + .05 * (3 - i))) if i < st else f15(m(a, .96)))
    for i in range(3): p.append(0 if st >= 4 else p[7] if fe else f15(m(a, .95 - .03 * i)))
    return p

# --- Boden 32x32 -------------------------------------------------------------
def pflaster():
    t = neu(32)
    for y in range(32):
        for x in range(32):
            r = y // 8; xx = (x + (4 if r % 2 else 0)) % 8; q = y % 8
            t[y][x] = 7 if xx == 7 or q == 7 else 3 if q == 0 else 5 if xx == 0 else 4 if q == 6 and R.random() < .4 else 1 + ((x + (4 if r % 2 else 0)) // 8 * 5 + r * 3) % 7 // 4
    return t
def gras():
    t = neu(32); koernen(t, .45)
    for _ in range(150):
        x, y = R.randrange(32), R.randrange(32); t[y][x] = R.choice((3, 8, 8)); t[(y + 1) % 32][x] = R.choice((4, 7))
    return t
def strasse():
    t = neu(32); koernen(t, .4)
    for _ in range(70): t[R.randrange(32)][R.randrange(32)] = R.choice((3, 4, 7))
    return t
def bordstein():                                                  # obere Haelfte Pflaster, Kante, Strasse
    p, s = pflaster(), strasse()
    t = p[:14] + [[3] * 32] * 1 + [[1 if x % 16 else 7 for x in range(32)] for _ in range(3)] + [[4] * 32] + [[7] * 32] + s[20:]
    return [list(r) for r in t]

# --- Staub 64x64, 8 Bit: Dichte in den oberen, Helligkeit in den unteren vier Bit --------------------
def wolke(saat):
    """Schwade statt Kugelhaufen: Hoehenfeld aus Buckeln, mit Rauschen zerfressen. Licht aus dem Gefaelle, von links oben. Der Rand franst aus, wenn die Palette die Dichte absenkt."""
    r = random.Random(saat); n = 64; ku = [(0, .05, .55)]
    for i in range(20):
        w, d = r.random() * 6.283, .20 + .52 * r.random() ** .8; ku.append((d * math.cos(w), d * math.sin(w) * .92, r.uniform(.18, .38)))
    f = [rausch(64, 64, g, g, saat * 10 + g) for g in (4, 8, 16, 29)]; H = []
    for y in range(n):
        z = []
        for x in range(n):
            u, v = (x - 31.5) / 32, (y - 31.5) / 32; h = 0
            for a, b, q in ku:
                e = q * q - (u - a) ** 2 - (v - b) ** 2
                if e > 0: h += (e / q * 1.5) ** 2.2
            h = h ** (1 / 2.2) * .62; t = f[0](x, y) * .40 + f[1](x, y) * .30 + f[2](x, y) * .19 + f[3](x, y) * .11 - .5
            rand = klemm((1 - math.hypot(u, v)) / .30, 0, 1); z.append((h * (1 + 1.3 * t) + .42 * t) * rand if h > 0 else 0)
        H.append(z)
    an = lambda x, y: H[klemm(y, 0, n - 1)][klemm(x, 0, n - 1)]; t = []
    for y in range(n):
        z = []
        for x in range(n):
            h = H[y][x]; gx = (an(x + 1, y) + an(x + 2, y) - an(x - 1, y) - an(x - 2, y)) * 3.6; gy = (an(x, y + 1) + an(x, y + 2) - an(x, y - 1) - an(x, y - 2)) * 3.6
            l = (gx * .55 + gy * .62) / math.sqrt(1 + gx * gx + gy * gy); s = klemm(.48 + .62 * l - .20 * (y / 63 - .45) - .10 * (x / 63 - .5) + (h - .4) * .22, 0, 1); korn = ((x * 2 + y * 3 + (x ^ y) * 5) % 8) / 8 - .5
            de = int(klemm(h / .62 * 15 + korn * 2.4, 0, 15)); z.append(de << 4 | int(klemm(s * 15 + korn * .9, 0, 15)) if de > 0 else 0)
        t.append(z)
    return t

def halb(t):                                                      # 32x32-Fassung: passt ganz in den Textur-Zwischenspeicher
    aus = []
    for y in range(0, 64, 2):
        z = []
        for x in range(0, 64, 2):
            v = [t[y][x], t[y][x + 1], t[y + 1][x], t[y + 1][x + 1]]; d = sum(a >> 4 for a in v) / 4; s = [a & 15 for a in v if a]
            z.append(int(d + .5) << 4 | int(sum(s) / len(s) + .5) if d >= .5 and s else 0)
        aus.append(z)
    return aus

# hell, dunkel: 0 Ziegelstaub in der Abendsonne, 1 Betonstaub, 3 Rauch (2 ist der Feuerball)
TINT = (((255, 212, 162), (112, 70, 74)), ((236, 208, 188), (100, 80, 94)), None, ((104, 82, 82), (40, 31, 40), 5))
def staubpalette(alter, hell, dunkel, zart=0):
    """Jung: dichter Kern, durchscheinender Saum. Aelter: alles durchscheinend, dann frisst sich die Wolke von aussen auf."""
    p = []; g = alter * .80; de0 = 5.5 + alter * 1.9 + zart
    for i in range(256):
        de, s = i >> 4, (i & 15) / 15
        if de == 0 or de <= g: p.append(0); continue
        c = f15([a + (b - a) * (s ** .72 * (1 - alter * .012)) for a, b in zip(dunkel, hell)]); p.append(c | (0x8000 if de < de0 else 0))
    return p
def feuerpalette(alter):
    p = []
    for i in range(256):
        de, s = i >> 4, (i & 15) / 15; g = alter * .92
        if de == 0 or de <= g: p.append(0); continue
        t = klemm((de - g) / 13 * .75 + s * .35 - alter * .045, 0, 1)
        c = (255 * min(1, t * 2.2), 255 * klemm(t * 1.9 - .45, 0, 1), 255 * klemm(t * 2.4 - 1.35, 0, 1))
        rauch = (70 + 40 * s, 58 + 34 * s, 54 + 30 * s); w = klemm(1.1 - t * 2.4, 0, 1)
        p.append(f15([a * (1 - w) + b * w for a, b in zip(c, rauch)]) | (0x8000 if de < g + 4 else 0))
    return p

# --- Himmel ------------------------------------------------------------------
def rausch(w, h, gx, gy, saat):
    r = random.Random(saat); g = [[r.random() for _ in range(gx)] for _ in range(gy + 2)]
    def an(x, y):
        fx, fy = x * gx / w, y * gy / h; i, j = int(fx), int(fy); u, v = fx - i, fy - j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v)
        q = lambda a, b: g[b][a % gx]
        return (q(i, j) * (1 - u) + q(i + 1, j) * u) * (1 - v) + (q(i, j + 1) * (1 - u) + q(i + 1, j + 1) * u) * v
    return an
def wolkenband():                                                 # 256x64, waagerecht kachelbar
    a, b, c = rausch(256, 64, 5, 5, 3), rausch(256, 64, 13, 11, 4), rausch(256, 64, 40, 26, 5); t = []
    for y in range(64):
        z = []
        for x in range(256):
            h = a(x, y) * .5 + b(x, y) * .32 + c(x, y) * .18; d = (h - .5) * 5.2 * math.sin(math.pi * (y + .5) / 64) ** .7
            z.append(int(klemm(d * 15, 0, 15)))
        t.append(z)
    return t
def stadt():                                                      # 256x64: 0 leer, 1-3 Haeuser, 4-6 Fenster, 7 Dunstrand
    t = neu(256, 64, 0); r = random.Random(8)
    for ebene, (hmin, hmax, n) in enumerate(((22, 50, 17), (12, 32, 19), (6, 17, 26))):
        for k in range(n):
            w = r.randrange(9, 24); h = r.randrange(hmin, hmax); x0 = int(k * 256 / n) + r.randrange(-3, 4)
            for x in range(x0, x0 + w):
                for y in range(64 - h, 64): t[y][x % 256] = 1 + ebene
            if r.random() < .4:                                   # Giebel, Schornstein, Mast
                for i in range(w // 2):
                    for x in range(x0 + i, x0 + w - i):
                        y = 63 - h - i
                        if y >= 0 and i < 9: t[y][x % 256] = 1 + ebene
            elif r.random() < .5:
                for y in range(max(0, 64 - h - 9), 64 - h): t[y][(x0 + w // 3) % 256] = 1 + ebene
            for y in range(64 - h + 3, 60, 4):
                for x in range(x0 + 2, x0 + w - 2, 3):
                    if r.random() < (.10, .16, .20)[ebene]: t[y][x % 256] = 4 + ebene; t[y + 1][x % 256] = 4 + ebene
    return t
def baum():                                                       # 64x64
    t = neu(64, 64, 0); r = random.Random(4); ku = [(32, 24, 17)] + [(32 + 19 * math.cos(w) * r.random() ** .4, 24 + 15 * math.sin(w) * r.random() ** .4, r.uniform(5, 9)) for w in [r.random() * 6.28 for _ in range(26)]]
    for y in range(34, 64):
        w = 2 + max(0, y - 58) // 2
        for x in range(32 - w, 32 + w): t[y][x] = 1 if x < 32 else 2
    for a, b, q in ku:
        for y in range(64):
            for x in range(64):
                d = math.hypot(x - a, y - b)
                if d < q and (d < q - 2 or r.random() < .55):
                    l = -(x - a) / q * .6 - (y - b) / q * .7 + r.uniform(-.35, .35); t[y][x] = int(klemm(5.5 + l * 3.2, 3, 9))
    return t
def lampe():                                                      # 16x64
    t = neu(16, 64, 0)
    for y in range(9, 64):
        for x in (7, 8): t[y][x] = 1 if x == 7 else 2
    for y in range(58, 64):
        for x in range(5, 11): t[y][x] = 1 if x < 8 else 2
    for y in range(1, 10):
        for x in range(4 + (y > 6), 12 - (y > 6)): t[y][x] = 10 if 2 < y < 9 else 2
    return t
def schein():
    return [[int(klemm((1 - math.hypot(x - 31.5, y - 31.5) / 31.5), 0, 1) ** 1.7 * 15 + ((x * 3 + y * 5) % 8) / 9) if math.hypot(x - 31.5, y - 31.5) < 31 else 0 for x in range(64)] for y in range(64)]
def kugel():
    return [[(lambda u, v: 0 if u * u + v * v > 1 else int(klemm(7 - 7 * (u * .6 + v * .7), 1, 14)))((x - 7.5) / 8, (y - 7.5) / 8) for x in range(16)] for y in range(16)]
def ladung():
    t = neu(16, 16, 0)
    for y in range(3, 13):
        for x in range(2, 14): t[y][x] = 1 if x in (2, 13) else (3 if (x // 3) % 2 else 4) if y not in (3, 12) else 2
    for y in range(5, 10):
        for x in range(5, 11): t[y][x] = 5
    t[7][7] = t[7][8] = 6
    return t

# --- Schrift 5x7, eigene Zeichnung; dazu Werkzeugbilder --------------------------------------------
SCHRIFT = {'A': '0E11111F111111', 'B': '1E11111E11111E', 'C': '0E11101010110E', 'D': '1E11111111111E', 'E': '1F10101E10101F', 'F': '1F10101E101010',
 'G': '0E11101713110F', 'H': '1111111F111111', 'I': '0E04040404040E', 'J': '0702020202120C', 'K': '11121418141211', 'L': '1010101010101F', 'M': '111B1515111111',
 'N': '11191513111111', 'O': '0E11111111110E', 'P': '1E11111E101010', 'Q': '0E11111115120D', 'R': '1E11111E141211', 'S': '0F10100E01011E', 'T': '1F040404040404',
 'U': '1111111111110E', 'V': '11111111110A04', 'W': '11111115151B11', 'X': '11110A040A1111', 'Y': '11110A04040404', 'Z': '1F01020408101F',
 '0': '0E11131519110E', '1': '040C040404040E', '2': '0E11010204081F', '3': '1F02040201110E', '4': '02060A121F0202', '5': '1F101E0101110E', '6': '0608101E11110E',
 '7': '1F010204080808', '8': '0E11110E11110E', '9': '0E11110F01020C', '%': '18190204081303', '.': '00000000000C0C', '-': '0000001F000000', ':': '000C0C000C0C00', '/': '00010204081000'}
def pack4(t): return [sum(z[x + i] << (4 * i) for i in range(4)) for z in t for x in range(0, len(z), 4)]
def pack8(t): return [z[x] | z[x + 1] << 8 for z in t for x in range(0, len(z), 2)]
def feld(n, typ, w): return f"static const {typ} {n}[{len(w)}] __attribute__((aligned(4)))={{{','.join(map(str, w))}}};\n"
def nebeneinander(*ts): return [sum((t[y] for t in ts), []) for y in range(len(ts[0]))]
def farben16(liste, stp=()): return [0 if c is None else f15(c) | (0x8000 if i in stp else 0) for i, c in enumerate(liste + [(0, 0, 0)] * (16 - len(liste)))]

# Lastansicht: acht Klassen (gruen bis 60 %, gelb bis 90 %, rot), je vier Risstufen. Relief bleibt, Stoff faellt weg.
LASTFARBE = [(44, 92, 58), (56, 132, 70), (84, 176, 84), (164, 168, 56), (214, 190, 52), (226, 136, 44), (216, 70, 46), (255, 48, 48)]
def lastpaletten():
    p = []
    for f in LASTFARBE:
        for st in range(4):
            m = lambda v: f15(tuple(c * v for c in f)); q = [0, m(1), m(.95), m(1.12), m(.8), m(.88), m(1.06), m(.7), m(.76)]
            for i in range(4): q.append(f15((18, 14, 18)) if i < st else m(.97))
            p += q + [m(.93), m(.9), m(.87)]
    return p

def main():
    k = kacheln(); atlas = [sum((k[r * 4 + s][y] for s in range(4)), []) for r in range(4) for y in range(16)]
    nk = [nahbild(t, 40 + i, i == 9) for i, t in enumerate(k[:16])]; nah = [sum((nk[r * 4 + s][y] for s in range(4)), []) for r in range(4) for y in range(32)]
    boden = nebeneinander(pflaster(), gras()) + nebeneinander(strasse(), bordstein())
    aus = '#include <stdint.h>\n' + feld('b_kacheln', 'uint16_t', pack4(atlas)) + feld('b_nah', 'uint16_t', pack4(nah)) + feld('b_boden', 'uint16_t', pack4(boden))
    w = [wolke(s) for s in (1, 2, 3, 6)]
    aus += feld('b_staub', 'uint16_t', pack8(nebeneinander(w[0], w[1]) + nebeneinander(w[2], w[3]) + nebeneinander(*(halb(t) for t in w))))
    aus += feld('b_wolken', 'uint16_t', pack4(wolkenband())) + feld('b_stadt', 'uint16_t', pack4(stadt()))
    dazu = [z + [0] * 64 for z in nebeneinander(vernagelt(), blind())] + neu(96, 48, 0); kl = kugel() + ladung() + neu(16, 32, 0)
    aus += feld('b_dinge', 'uint16_t', pack4(nebeneinander(baum(), schein(), lampe(), kl, dazu)))
    p = []
    for a in range(len(ART)):
        for d in range(6):
            for s in range(5): p += palette(a, d, s)
    while len(p) % (384): p.append(0)
    aus += feld('p_kacheln', 'uint16_t', p)
    s = []
    for t in TINT:
        for a in range(16): s += staubpalette(a, *t) if t else feuerpalette(a)
    aus += feld('p_staub', 'uint16_t', s)
    sch = [0] + [0x8000 | f15((i * 5.6, i * 5.0, i * 3.5)) for i in range(1, 16)]                      # abziehend: kuehler Schatten
    wo = [0] + [0x8000 | f15((i * 9.5, i * 4.6, i * 2.6)) for i in range(1, 16)]                          # dazuzaehlend: von unten beleuchtet
    st = farben16([None, (118, 74, 88), (84, 52, 72), (52, 34, 52), (250, 190, 110), (240, 170, 86), (255, 206, 120)])
    ba = farben16([None, (70, 46, 36), (42, 28, 26), (62, 38, 26), (92, 50, 26), (130, 66, 28), (170, 88, 34), (204, 116, 42), (228, 146, 58), (244, 178, 84), (255, 226, 160)])
    sn = [0] + [0x8000 | f15((i * 11, i * 7.4, i * 3.6)) for i in range(1, 16)]
    ku = farben16([None] + [(18 + i * 9, 18 + i * 9, 24 + i * 9) for i in range(14)])
    la = farben16([None, (60, 30, 24), (90, 40, 30), (196, 60, 44), (166, 46, 36), (36, 34, 40), (255, 90, 60)])
    kn = [0] + [0x8000 | f15((60 + i, 50 + i, 40 + i)) for i in range(15)]
    p2 = sch + wo + st + ba + sn + ku + la + kn
    aus += feld('p_dinge', 'uint16_t', p2)
    aus += feld('p_last', 'uint16_t', lastpaletten())
    aus += 'enum {' + ','.join(f'A_{a[0]}' for a in ART) + ',ARTEN};\nstatic const uint8_t art_bild[]={' + ','.join(str(a[1]) for a in ART) + '};\n'
    open(sys.argv[1], 'w').write(aus)
    if len(sys.argv) > 2: vorschau(sys.argv[2], atlas, boden, w)

def vorschau(pfad, atlas, boden, w):
    farbe = lambda v: ((v & 31) * 8, (v >> 5 & 31) * 8, (v >> 10 & 31) * 8) if v else (255, 0, 255)
    B, H = 768, 640; bild = [[(40, 40, 48)] * B for _ in range(H)]
    zu = [0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]
    for st in range(3):
        for y in range(64):
            for x in range(64):
                a = zu[y // 16 * 4 + x // 16]; c = farbe(palette(a, 2, (0, 2, 4)[st])[atlas[y][x]])
                for j in range(4):
                    for i in range(4): bild[y * 4 + j][st * 256 + x * 4 + i] = c
    pp = {0: 16, 1: 17, 2: 18, 3: 16}
    for y in range(64):
        for x in range(64):
            c = farbe(palette(pp[y // 32 * 2 + x // 32], 5, 0)[boden[y][x]])
            for j in range(4):
                for i in range(4): bild[260 + y * 4 + j][x * 4 + i] = c
    for n, (alter, art) in enumerate(((0, 0), (4, 0), (8, 0), (1, 1), (0, 2), (4, 2), (8, 2), (11, 2))):
        pal = feuerpalette(alter) if art == 2 else staubpalette(alter, *TINT[art])
        for y in range(64):
            for x in range(64):
                v = pal[w[n % 4][y][x]]
                if v:
                    c = farbe(v & 0x7fff); ox, oy = 264 + (n % 4) * 126, 264 + n // 4 * 128
                    for j in range(2):
                        for i in range(2): bild[oy + 2 * y + j][min(B - 1, ox + 2 * x + i)] = c if not v & 0x8000 else tuple((q + 44) // 2 for q in c)
    roh = b''.join(b'\0' + bytes(v for c in z for v in c) for z in bild); t = lambda n, d: struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
    open(pfad, 'wb').write(b'\x89PNG\r\n\x1a\n' + t(b'IHDR', struct.pack('>2I5B', B, H, 8, 2, 0, 0, 0)) + t(b'IDAT', zlib.compress(roh)) + t(b'IEND', b''))
if __name__ == "__main__": main()
