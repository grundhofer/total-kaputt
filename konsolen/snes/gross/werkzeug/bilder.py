#!/usr/bin/env python3
"""Erzeugt alle Daten des Spiel-ROMs. bilder.py ZIELORDNER
Was allen Leveln gemeinsam ist, steht hier: Adresstabellen, Staub, Sprites, Schrift. Je Level: tafeln.py und stil/. Blockbilder: stempel.py. Lage im ROM: code.py."""
import math, os, random, struct, sys
from welt import *
from grund import *
import schrift, stempel, tafeln, texte
Z = sys.argv[1]; os.makedirs(Z, exist_ok=True)
def schreib(n, b): open(os.path.join(Z, n), 'wb').write(b)
def worte(l): return struct.pack(f'<{len(l)}H', *[v & 65535 for v in l])
def bitebenen(t, n):
    a = bytearray(8 * n)
    for y in range(8):
        for x in range(8):
            for e in range(n):
                if t[y * 8 + x] >> e & 1: a[(e >> 1) * 16 + y * 2 + (e & 1)] |= 128 >> x
    return bytes(a)

import subprocess                                                # eigene Programme: sie rechnen auf mehreren Kernen
hier = os.path.dirname(os.path.abspath(__file__))
subprocess.run([sys.executable, os.path.join(hier, 'tafeln.py'), os.path.join(Z, 'saetze')], check=True)
LEVEL = [v['nr'] for v in tafeln.level_daten()]

# ---------------------------------------------------------------- Adresstabellen
W, RAUM, BMP, BUF, KARTE, DIRTY, Q, EV = 0x2000, 0x3000, 0x4000, 0x8000, 0x9000, 0xA000, 0xB000, 0xC000    # BW-RAM, Bank $40
BIAS = 272
slotkarte = []
for n in range(SN * 32):
    r, c = divmod(n, 32); slotkarte.append(KARTE + (r & 1) * 2048 + (r >> 1) * 64 + c * 2)
schreib('slotkarte.bin', worte(slotkarte))
def slot(x, d, h): return 2 * ((x + d - 2 * h - 2 - S0) * 32 + x - d + 16)      # Dreieck oben rechts
schreib('eslot.bin', worte([slot(i & 15, i >> 4 & 15, i >> 8) for i in range(2560)]))
schreib('tiefe.bin', bytes((i & 15) + (i >> 4 & 15) + (i >> 8) for i in range(2560)))
schreib('blick.bin', b''.join(bytes((lambda q: q[1] << 4 | q[0] if 0 <= q[0] < 16 and 0 <= q[1] < 16 else 0)(f(v, b & 15, b >> 4)) for b in range(256)) for f in (vor, zurueck) for v in range(4)))
schreib('himmel.bin', b''.join(open(os.path.join(Z, 'saetze', f'{n:02d}_himmel.bin'), 'rb').read() for n in LEVEL))

# ---------------------------------------------------------------- Staub: 81 Muster zu 16x16, 2 Bit
# Dichte 0..2 an den vier Ecken. Jede zweite Spalte wird gespiegelt gezeigt, deshalb kommt das Licht genau von oben.
# Fuer die beiden haeufigsten Muster (ueberall 1, ueberall 2) gibt es vier Zeichnungen mit gleichem Rand.
BAYER = (0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)
RAND = ((0, 1, 7.6), (8, 15, 5.4))                                # gemeinsame Ballen am Rand, damit alle Fassungen aneinander passen
BALLEN = [RAND + b for b in (((7.5, 8, 6.6),), ((6, 6.5, 5.4), (10.5, 9.5, 5.2)), ((10, 6, 5), (4.5, 9, 4.6), (9.5, 11, 3.6)), ((7.5, 7.5, 7.4),))]
def ballen(u, v, f):                                              # -> (Hoehe, Licht) des vordersten Ballens
    h = (0, 0)
    for cx, cy, r in BALLEN[f]:
        for oy in (-16, 0, 16):
            for ox in (-16, 0, 16):
                dx, dy = u - cx - ox, v - cy - oy; q = 1 - (dx * dx + dy * dy) / (r * r)
                if q > h[0]: h = (q, (-dy * .9 - abs(dx) * .15) / r)
    return h
def staubbild(e, f=0):
    t = [0] * 256
    for y in range(16):
        for x in range(16):
            u, v = (x + .5) / 16, (y + .5) / 16
            D = (e[0] * (1 - u) + e[1] * u) * (1 - v) + (e[2] * (1 - u) + e[3] * u) * v
            H, licht = ballen(x + .5, y + .5, f); gy = (e[2] + e[3] - e[0] - e[1]) / 2
            if D + H * .75 < .8: continue
            if D < .75 and (x + y) & 1 and H < .45: continue
            if max(e) == 2 and D - 1 + (H - .62) * .95 < .42 and (x + y) & 1: continue      # Rand der dichten Wolke folgt den Ballen; davor jeder zweite Punkt: das wirkt so dicht wie die duenne Wolke daneben, man sieht die Kachelgrenze nicht
            l = 2.02 + licht * .7 + gy * .2 + (H - .62) * .5 + (BAYER[(y & 3) * 4 + (x & 3)] - 7.5) * .035
            if min(e) == 2 or e == [1] * 4: q = math.hypot(x - 7.5, y - 7) / 7.5; l += (0, .6, -.65, .2)[f] * max(0, 1 - q * q)      # grosse helle und dunkle Ballen
            t[y * 16 + x] = max(1, min(3, int(l + .5)))
    return t
def uebergang(f):                                                 # erste Reihe im Schatten: oben haengen noch helle Ballen herein (heller Schattenton = mittlerer Lichtton)
    t = staubbild([2] * 4, f)
    for y in range(16):
        for x in range(16):
            if y + .5 + (BAYER[(y & 3) * 4 + (x & 3)] - 7.5) * .28 < 4 + 8 * math.sqrt(1 - ((x - 7.5) / 8) ** 2): t[y * 16 + x] = 3 if t[y * 16 + x] > 1 else 2
    return t
staub = [bytes(64)] * 512
def lege_staub(m, t):
    b = (m // 8) * 32 + (m % 8) * 2
    for q in range(4): staub[b + (q & 1) + (q >> 1) * 16] = bytes(t[(y + (q >> 1) * 8) * 16 + x + (q & 1) * 8] for y in range(8) for x in range(8))
    return b
for m in range(1, 81): lege_staub(m, staubbild([m // 27, m // 9 % 3, m // 3 % 3, m % 3]))
zweit = {(80, f): lege_staub(80 + f, staubbild([2] * 4, f)) for f in (1, 2, 3)} | {(40, f): lege_staub(83 + f, staubbild([1] * 4, f)) for f in (1, 2, 3)}
muster = []
rand87 = lege_staub(87, uebergang(0))                              # letzter freier Platz vor der Schrift
for v in range(16):                                               # ab 8: unter einer hellen dichten Zelle
    for m in range(81):
        e = [m // 27, m // 9 % 3, m // 3 % 3, m % 3]; n = m if not v & 1 else e[1] * 27 + e[0] * 9 + e[3] * 3 + e[2]
        b = rand87 if m == 80 and v > 7 else zweit[m, v >> 1 & 3] if (m, v >> 1 & 3) in zweit else (n // 8) * 32 + (n % 8) * 2
        muster.append(b | (0x4000 if v & 1 else 0) | (0x2000 if 2 in e else 0))
for i, t in enumerate(schrift.KACHELN): staub[schrift.ERSTE + i] = bytes(v for r in t for v in r)      # Schrift hinter den Staubbildern
schreib('staub.bin', b''.join(bitebenen(t, 2) for t in staub))
schreib('staubmuster.bin', worte(muster))

# ---------------------------------------------------------------- Stempel: Blockbild je Winkel als Programm
from stempel import dreh, proj
STBANK = (0xC4, 0xC5, *range(0xC8, 0xCC), *range(0xCD, 0xDF))      # $CC gehoert dem WRAM-Code, ab $DF alles den Szenen
subprocess.run([sys.executable, os.path.join(hier, 'stempel.py'), Z, str(BMP)] + [str(b) for b in STBANK], check=True)
STZAHL = int(open(os.path.join(Z, 'stempel_pruefzahl.txt')).read().split()[1])
# Bildvektoren der Achsen x, d, h je Winkel (8.8), 256 Winkel = 180 Grad: die Lage dreht viermal feiner als das Blockbild, sonst ruckt die Zeitlupe
ve = []
for achse, vz in ((0, 1), (1, 1), (0, -1), (1, -1)):                # kippt nach +x, +d, -x, -d
    for wi in range(256):
        R = dreh(achse, vz * wi * math.pi / 256)
        for i in range(3):
            p = proj((R[0][i], R[1][i], R[2][i])); ve += [round(p[0] * 256), round(p[1] * 256)]
        T = [sum(R[r][i] for r in range(3)) for i in range(3)]
        ve += [sum((T[i] < 0) << i for i in range(3)), 0]
schreib('vektoren.bin', worte(ve))

# ---------------------------------------------------------------- Sprites: Seite 0 Reihen 12..15 und Seite 1
obj = [bytes(64)] * 512
def lege(t0, b, h, punkt):                                        # punkt(x,y) -> Farbe
    for ty in range(h // 8):
        for tx in range(b // 8):
            obj[t0 + ty * 16 + tx] = bytes(punkt(tx * 8 + x, ty * 8 + y) & 15 for y in range(8) for x in range(8))
for t0, m, n in ((256, stempel.ST_ZIEGEL, 8), (288, stempel.ST_STEIN, 4), (296, stempel.ST_BRETT, 4)):   # fliegende Bloecke, 8 oder 4 Drehstufen
    for wi in range(n):
        sp = stempel.wuerfel(m, wi & 1, wi * math.pi / 2 / n, .72); lege(t0 + wi * 2, 16, 16, lambda x, y: sp.get((x - 8, y - 8), 0))
zf = random.Random(2)
for mi, fa in enumerate(((2, 3, 4, 1, 6), (12, 13, 10, 11, 12), (8, 9, 8, 14, 9))):          # Splitter
    for wi in range(4):
        teile = [(zf.uniform(2, 13), zf.uniform(2, 13), zf.uniform(1.2, 2.9), zf.uniform(0, 3), fa[i % 5]) for i in range(5 if wi & 1 else 4)]
        def pk(x, y):
            for cx, cy, r, wl, f in teile:
                a = (x + .5 - cx) * math.cos(wl) + (y + .5 - cy) * math.sin(wl); b = (y + .5 - cy) * math.cos(wl) - (x + .5 - cx) * math.sin(wl)
                if abs(a) < r and abs(b) < r * .62: return f if b < r * .2 else 14 if r > 2 else f
            return 0
        lege(352 + mi * 32 + wi * 2, 16, 16, pk)
from stil.basis import busch, sperre
lege(360, 32, 32, busch)                                           # Reihen 6..9 der Seite 1, Spalten 8..11: ueberschreibt das Requisit des Levels
lege(364, 32, 32, sperre)                                          # Absperrung: zwei Boecke, zwei rot-weisse Latten, laeuft entlang der x-Achse
def ladung(x, y):                                                   # drei Stangen mit Band und Zuender
    if 3 <= x <= 11 and 5 <= y <= 13: return 6 if x in (5, 8, 11) else 12 if y == 9 else 5 if x in (3, 6, 9) or y < 7 else 5 if (x + y) % 5 else 6
    if (x, y) in ((8, 4), (9, 3), (10, 2), (11, 2)): return 10
    return 3 if (x - 13) ** 2 + (y - 2) ** 2 < 3 else 0
lege(428, 16, 16, ladung)
def zeichen(z):
    return lambda x, y: {'.': 0, '#': 1, 'w': 2, 'g': 3, 'o': 4, 'r': 5}[z[y][x]] if y < len(z) and x < len(z[y]) else 0
mark = ['.......##.......', '.....##ww##.....', '...##ww..ww##...', '.##ww......ww##.', '#ww..........ww#', '#w............w#', '................', '................',
        '................', '................', '#w............w#', '#ww..........ww#', '.##ww......ww##.', '...##ww..ww##...', '.....##ww##.....', '.......##.......']
lege(424, 16, 16, zeichen(mark))                                   # Zielmarke
lege(426, 16, 16, lambda x, y: 0 if (x - 7.5) ** 2 + (y - 7.5) ** 2 > 38 else 2 if (x - 5) ** 2 + (y - 5) ** 2 < 4 else 8 if (x - 6) ** 2 + (y - 6) ** 2 < 14 else 7 if (x - 7) ** 2 + (y - 7) ** 2 < 28 else 12)
def blitz(r, za):
    def f(x, y):
        X, Y = x - 15.5, y - 15.5; q = math.hypot(X, Y); w_ = math.atan2(Y, X); R = r * (.62 + .38 * abs(math.cos(w_ * za + r)))
        return 0 if q > R else 13 if q < R * .45 else 3 if q < R * .66 else 4 if q < R * .85 else 5
    return f
lege(448, 32, 32, blitz(11, 2.5)); lege(452, 32, 32, blitz(16, 3.5))
def hammer(x, y):
    X = (x - 16) * .8 + (y - 16) * .6; Y = -(x - 16) * .6 + (y - 16) * .8
    if -9 < X < 1 and -11 < Y < -4: return 9 if Y < -9 else 8 if Y < -6 else 7
    if -6 < X < -2 and -4 <= Y < 13: return 11 if X < -4.5 else 10
    return 0
lege(456, 32, 32, hammer)
# Reihen 12 bis 15 der Seite 0: Ziffern 1-4 fuer die Zuendstufe, vier Flammen, Farbfelder der Lastansicht, Pfeil, Punkt der Flugbahn, Funke
ziffern = ['..##....', '.###....', '..##....', '..##....', '..##....', '.####...'], ['.###....', '...##...', '...##...', '..##....', '.##.....', '.####...'], ['.###....', '...##...', '..##....', '...##...', '...##...', '.###....'], ['.#..#...', '.#..#...', '.#..#...', '.#####..', '....#...', '....#...']
for i, z in enumerate(ziffern):                                     # dunkle Scheibe mit heller Ziffer
    def zi(x, y, z=z):
        q = (x - 7.5) ** 2 + (y - 7.5) ** 2
        if q > 42: return 0
        u, v = x - 4, y - 5
        return 2 if 0 <= v < 6 and 0 <= u < 8 and z[v][u] == '#' else 9 if q > 30 else 1
    lege(320 + i * 2, 16, 16, zi)
def flamme(ph):
    def f(x, y):
        aus = 0
        for cx, hoehe, br, z in ((7.5, 13, 5.2, 0), (4.5, 8, 3, 2.1), (11, 9, 3, 4.2)):
            t = (15.5 - y) / (hoehe + 1.6 * math.sin(ph * math.pi / 2 + z))
            if not 0 <= t < 1: continue
            m = cx + 1.8 * t * math.sin(t * 5 + ph * math.pi / 2 + z); w = br * (1 - t) ** .75 * (.75 + .25 * min(1, t * 5)); q = abs(x - m) / max(w, .01)
            if q < 1: aus = max(aus, 4 if q < .3 and t < .55 else 3 if q < .55 and t < .75 else 2 if q < .8 else 1)
        return {0: 0, 1: 6 if y > 3 else 5, 2: 5, 3: 4, 4: 3}[aus] if aus < 4 or y < 12 else 2
    return f
for i in range(4): lege(328 + i * 2, 16, 16, flamme(i))
for i, (h, d) in enumerate(((7, 8), (9, 10), (11, 12))): lege(224 + i * 2, 16, 16, lambda x, y, h=h, d=d: 0 if x > 7 or y > 7 else 1 if x in (0, 7) or y in (0, 7) else h if x < 6 and y < 6 else d)
lege(232, 16, 16, lambda x, y: 2 if (x - 7.5) ** 2 + (y - 7.5) ** 2 < 2.4 else 1 if (x - 7.5) ** 2 + (y - 7.5) ** 2 < 6 else 0)
# Glasscherben (Palette 0), Rieselkoerner (1), Funken (3), Staubstoesse der Druckwelle (1)
for i, pk in enumerate((((4, 3), (10, 6), (6, 11), (12, 12)), ((8, 2), (3, 8), (11, 10), (6, 13)))):
    def glas(x, y, pk=pk, i=i):
        for j, (cx, cy) in enumerate(pk):
            a, b = x - cx, y - cy; f = (i + j) & 1
            if (0 <= a <= 2 and 0 <= b <= a) if f else (abs(a) + abs(b) < 2): return 2 if a == b or (a, b) == (0, 0) else 15 if a > 0 else 14
        return 0
    lege(460 + i * 2, 16, 16, glas)
for i, pk in enumerate((((5, 1, 4), (9, 4, 13), (7, 9, 3), (11, 12, 12)), ((6, 3, 13), (10, 7, 4), (8, 13, 12), (4, 10, 3)))):
    lege(492 + i * 2, 16, 16, lambda x, y, pk=pk: next((f if y == cy else 14 for cx, cy, f in pk if x in (cx, cx + 1) and y in (cy, cy + 1) and not (x > cx and y > cy)), 0))
for i, pk in enumerate((((4, 5), (11, 3), (8, 11)), ((6, 8), (12, 10), (3, 2)))):
    lege(236 + i * 2, 16, 16, lambda x, y, pk=pk: next((3 if (x, y) == (cx, cy) else 4 if abs(x - cx) + abs(y - cy) == 1 else 5 for cx, cy in pk if abs(x - cx) + abs(y - cy) < 2), 0))
def stoss(r, dicht):
    def f(x, y):
        q = math.hypot(x - 7.5, (y - 8) * 1.25) + (rnd(x // 2, y // 2, int(r)) - 128) / 90
        if q > r or ((x + y) & 1 and q > r * dicht): return 0
        return 13 if (x - 7.5) + (y - 8) * 1.4 < -r * .35 else 12 if (x - 7.5) + (y - 8) < r * .5 else 11
    return f
for t0, r, di in ((430, 7, .75), (230, 6, .4), (234, 4.5, 0)): lege(t0, 16, 16, stoss(r, di))
# Schriftzug 224x32 aus Ziegeln, liegt im Feld des grossen Stuecks (frei, solange nichts kippt). 7 Sprites zu 32x32
# Eigene Buchstaben, 17x28 Punkte, Striche 6 breit: elf Buchstaben und eine Luecke passen so in eine Zeile. TOTAL steht, KAPUTT ist kaputt
def ecken(x, y, b, h, r): return 0 <= x < b and 0 <= y < h and min(x, b - 1 - x) + min(y, h - 1 - y) >= r
BUCH = {
    'T': lambda x, y: y < 7 or 5 <= x < 12,
    'O': lambda x, y: ecken(x, y, 17, 28, 4) and not ecken(x - 6, y - 6, 5, 16, 1),
    'A': lambda x, y: (y > 7 or ecken(x, y, 17, 28, 5)) and not ecken(x - 6, y - 6, 5, 8, 1) and not (6 <= x < 11 and y >= 19),
    'L': lambda x, y: x < 7 or y >= 21,
    'K': lambda x, y: x < 6 or 0 <= x - (16 - y * .8) + 5 < 8 and y < 15 or 0 <= x - (16 - (27 - y) * .8) + 5 < 8 and y > 12,
    'P': lambda x, y: x < 6 or ecken(x + 9, y, 26, 17, 4) and not ecken(x - 6, y - 6, 5, 5, 1) and y < 17,
    'U': lambda x, y: (y < 20 or ecken(x, y, 17, 28, 4)) and not (6 <= x < 11 and (y < 21 or y == 21 and 6 < x < 10))}
def logo():
    m = {}; weg = {(6, 1, 1), (7, 6, 1), (8, 0, 0), (9, 6, 1), (9, 0, 0), (10, 3, 1), (11, 0, 0), (11, 5, 1)}      # fehlende Steine: Buchstabe, Lage, Seite
    for i, c in enumerate('TOTAL KAPUTT'):
        if c == ' ': continue
        x0 = 2 + i * 19 - (7 if i > 5 else 0)
        for y in range(28):
            for x in range(17):
                if BUCH[c](x, y) and not ((i, y // 4, x > 8) in weg and (x < 3 + (y & 1) or x > 13 - (y & 1))): m[x0 + x, 1 + y] = 1
    aus = {}
    for (x, y) in m:
        lage = (y - 1) // 4; q = (x + (4 if lage & 1 else 0)) % 8; stein = rnd(lage, (x + (4 if lage & 1 else 0)) // 8, 5)
        c = 2 if (y - 1) % 4 == 3 or q == 7 else 5 if stein > 170 else 3 if stein < 40 else 4
        if c > 2 and (y - 1) % 4 == 0: c = min(6, c + 1)
        if (x, y - 1) not in m: c = 10
        elif (x, y - 2) not in m or (x - 1, y) not in m: c = 9 if c > 2 else 8
        elif (x, y + 1) not in m or (x + 1, y) not in m: c = 11
        aus[x, y] = c
    riss = random.Random(31)                                      # ein Riss laeuft durch KAPUTT, haarfein schon durch TOTAL
    y = 12.0
    for x in range(0, 224):
        y += riss.choice((-1, -.5, 0, .5, 1)); y = max(5, min(25, y))
        if riss.random() < (.03 if x < 96 else .09): y += riss.choice((-5, 5))
        for d in range(1 if x < 96 else 2):
            if (x, int(y) + d) in m: aus[x, int(y) + d] = 1
        if x >= 96 and (x, int(y) + 2) in m: aus[x, int(y) + 2] = 6      # Bruchkante faengt Licht
    for (x, y) in list(m):                                          # Schatten nach rechts unten
        for d in (1, 2):
            if (x + d, y + d) not in m: aus.setdefault((x + d, y + d), 1)
    assert all(0 <= x < 224 and 0 <= y < 32 for x, y in aus)
    return aus
lo = logo(); feld = [bytes(64)] * 128
for i in range(7):
    for ty in range(4):
        for tx in range(4): feld[(i // 4) * 64 + ty * 16 + (i % 4) * 4 + tx] = bytes(lo.get((i * 32 + tx * 8 + x, ty * 8 + y), 0) for y in range(8) for x in range(8))
schreib('logo.bin', b''.join(bitebenen(t, 4) for t in feld))
tb, th = texte.baue(); schreib('texte.bin', tb); open(os.path.join(Z, 'texte.h'), 'w').write('/* erzeugt von texte.py */\n' + th)
schreib('obj.bin', b''.join(bitebenen(t, 4) for t in obj))
sinus = [round(2.4 * math.sin(i * math.pi / 32) + 1.3 * math.sin(i * math.pi / 16 + 1)) & 0x3ff for i in range(64 * 6)]
schreib('welle.bin', worte(sinus))

# ---------------------------------------------------------------- Maschinencode, den kein Mensch tippen will
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'code.py')).read())
