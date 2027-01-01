#!/usr/bin/env python3
"""Schrift, Zeichen, Schriftzug, Sand, Absperrband, Flammen und alle Texte als C-Felder.   anzeige.py BILDER.h TEXTE.h TEXTE.c [VORSCHAU.png]
Texte: spiel/texte/texte.tsv. Jedes Zeichen wird eine Nummer; Bildzeichen haben eigene Breiten. Kein fremdes Bildmaterial."""
import math, random, re, sys
from pathlib import Path
W = Path(__file__).resolve().parents[3]; R = random.Random(77)
klemm = lambda v, a=0, b=255: a if v < a else b if v > b else v
def f15(c): r, g, b = (int(klemm(v)) for v in c); return (r >> 3) | (g >> 3) << 5 | (b >> 3) << 10 or 1
def neu(w, h, v=0): return [[v] * w for _ in range(h)]
def pack4(t): return [sum(z[x + i] << (4 * i) for i in range(4)) for z in t for x in range(0, len(z), 4)]
def feld(n, typ, w): return f"static const {typ} {n}[{len(w)}] __attribute__((aligned(4)))={{{','.join(map(str, w))}}};\n"

# --- Schrift 5x7, eigene Zeichnung ---------------------------------------------------------------------------------------
S = {'A': '0E11111F111111', 'B': '1E11111E11111E', 'C': '0E11101010110E', 'D': '1E11111111111E', 'E': '1F10101E10101F', 'F': '1F10101E101010',
 'G': '0E11101713110F', 'H': '1111111F111111', 'I': '0E04040404040E', 'J': '0702020202120C', 'K': '11121418141211', 'L': '1010101010101F', 'M': '111B1515111111',
 'N': '11191513111111', 'O': '0E11111111110E', 'P': '1E11111E101010', 'Q': '0E11111115120D', 'R': '1E11111E141211', 'S': '0F10100E01011E', 'T': '1F040404040404',
 'U': '1111111111110E', 'V': '11111111110A04', 'W': '11111115151B11', 'X': '11110A040A1111', 'Y': '11110A04040404', 'Z': '1F01020408101F',
 '0': '0E11131519110E', '1': '040C040404040E', '2': '0E11010204081F', '3': '1F02040201110E', '4': '02060A121F0202', '5': '1F101E0101110E', '6': '0608101E11110E',
 '7': '1F010204080808', '8': '0E11110E11110E', '9': '0E11110F01020C', '%': '18190204081303', '.': '00000000000C0C', '-': '0000001F000000', ':': '000C0C000C0C00', '/': '00010204081000',
 '!': '04040404040004', "'": '0C040800000000', '(': '02040808080402', ')': '08040202020408', '+': '0004041F040400', ',': '000000000C0408', '?': '0E110102040004', '€': '06091C081C0906'}
UML = {'Ä': '0A00' + '0E11111F1111', 'Ö': '0A00' + '0E111111110E', 'Ü': '0A00' + '11111111110E'}          # acht Reihen: Punkte, Luft, sechs Reihen Buchstabe
ALLE = "ABCDEFGHIJKLMNOPQRSTUVWXYZÄÖÜ!%'()+,-./0123456789:?€"
def reihen(z): return [0] + list(bytes.fromhex(S[z])) if z in S else list(bytes.fromhex(UML[z]))
def setze(t, x0, y0, b, breite, f=1, schatten=2):
    for y, v in enumerate(b):
        for x in range(breite):
            if v >> (breite - 1 - x) & 1: t[y0 + y][x0 + x] = f
    if schatten:
        for y in range(len(b), -1, -1):
            for x in range(breite, -1, -1):
                if y and x and t[y0 + y - 1][x0 + x - 1] == f and t[y0 + y][x0 + x] == 0: t[y0 + y][x0 + x] = schatten

seite = neu(128, 256); zeichen = []                                # (u, v, w)
for i, z in enumerate(ALLE): setze(seite, i % 16 * 8, i // 16 * 9, reihen(z), 5); zeichen.append((i % 16 * 8, i // 16 * 9, 7))
# Bildzeichen: Farben 1 hell, 2 Schatten, 3 Knopf, 4 Knopf Rand, 5 blau, 6 rot, 7 rosa, 8 gruen, 9 Gold hell, 10 Gold, 11 Gold dunkel, 12 grau, 13 dunkelgrau
def knopf(x0, y0, art):
    for y in range(9):
        for x in range(11):
            d = math.hypot(x - 5, (y - 4) * 1.18)
            if d < 5.5: seite[y0 + y][x0 + x] = 3 if d < 4.4 else 4
    P = {'X': [(i, i) for i in range(-2, 3)] + [(i, -i) for i in range(-2, 3)], 'O': [(-2, 0), (2, 0), (-2, 1), (-2, -1), (2, 1), (2, -1), (0, -2), (-1, -2), (1, -2), (0, 2), (-1, 2), (1, 2)],
         'Q': [(a, b) for a in range(-2, 3) for b in range(-2, 3) if 2 in (abs(a), abs(b))], 'D': [(0, -2), (-1, -1), (1, -1), (-1, 0), (1, 0), (-2, 1), (2, 1), (-2, 2), (-1, 2), (0, 2), (1, 2), (2, 2)]}[art]
    for a, b in P: seite[y0 + 4 + b][x0 + 5 + a] = 'XOQD'.index(art) + 5
def taste(x0, y0, wort, w):
    for y in range(9):
        for x in range(w):
            r = (x in (0, w - 1)) + (y in (0, 8))
            if r < 2: seite[y0 + y][x0 + x] = 4 if r else 3
    x = x0 + 2
    for z in wort:
        b = reihen(z)[1:]
        for j in range(7):
            for i in range(5):
                if b[j] >> (4 - i) & 1: seite[y0 + 1 + j][x + i] = 1
        x += 6
ZX = {}; x = 0
for n, a in (('TUN', 'X'), ('ZUEND', 'O'), ('WERKZEUG', 'Q'), ('STUFE', 'D')): knopf(x, 36, a); ZX[n] = (x, 36, 11); x += 12
for n, w in (('LAST', 'R1'), ('L1', 'L1'), ('L2', 'L2'), ('R2', 'R2')): b = 6 * len(w) + 3; taste(x, 36, w, b); ZX[n] = (x, 36, b); x += b + 1
x = 0
for n, w in (('ZURUECK', 'SELECT'), ('START', 'START')): b = 6 * len(w) + 3; taste(x, 45, w, b); ZX[n] = (x, 45, b); x += b + 1
def stern(x0, y0, r, voll, tab=None):
    def in_(px, py):
        a = math.atan2(px, -py) % (math.tau / 5); a = min(a, math.tau / 5 - a); d = math.hypot(px, py); ri = r * .45; s = math.pi / 5
        nx, ny = r - ri * math.cos(s), -ri * math.sin(s); return d * math.cos(a) * (ri * math.sin(s)) + d * math.sin(a) * (r - ri * math.cos(s)) < r * ri * math.sin(s)
    n = int(2 * r + 2)
    for y in range(n):
        for x_ in range(n):
            px, py = x_ - r, y - r - .1 * 0
            if in_(px, py):
                rand = not all(in_(px + a, py + b) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                seite[y0 + y][x0 + x_] = (11 if rand else 9 if px + py < -r * .15 else 10) if voll else (12 if rand else 13)
stern(76, 45, 4.5, 1); ZX['STERN1'] = (76, 45, 11); stern(88, 45, 4.5, 0); ZX['STERN0'] = (88, 45, 11)
def haus(x0, y0):                                                # kleines Haus fuer den Nachbarn
    for y in range(9):
        for x_ in range(11):
            if y < 4 and abs(x_ - 5) <= y + 1: seite[y0 + y][x0 + x_] = 4 if y == 0 or abs(x_ - 5) == y + 1 else 12
            elif y >= 4 and 1 <= x_ <= 9: seite[y0 + y][x0 + x_] = 4 if x_ in (1, 9) or y == 8 else 3 if x_ in (3, 7) and y in (5, 6) else 1
haus(100, 45); ZX['HAUS'] = (100, 45, 11)
stern(0, 80 + 134, 11, 1); stern(24, 80 + 134, 11, 0)            # grosse Sterne 24x24
# Pfeil fuer Menue und Levelwahl 10x15
for y in range(15):
    for x_ in range(9):
        if x_ <= 8 - abs(y - 7) * 8 // 7: seite[214 + y][48 + x_] = 1 if y < 8 else 9
        elif x_ == 9 - abs(y - 7) * 8 // 7: seite[214 + y][48 + x_] = 2
def werkzeuge():                                                 # Hammer, Kanone, Ladung, je 24x24; eigene Palette
    t = neu(128, 24)
    def fl(x0, y0, x1, y1, v):
        for y in range(y0, y1):
            for x in range(x0, x1): t[y][x] = v
    for i in range(15): fl(5 + i, 17 - i, 8 + i, 20 - i, 4 if i % 3 else 5)
    for i in range(10): fl(11 + i, 1 + i, 16 + i, 6 + i, 6 if i < 3 else 7 if i < 8 else 8)
    for i in range(16): fl(26 + i, 14 - i // 2, 28 + i, 20 - i // 2, 8); fl(26 + i, 14 - i // 2, 28 + i, 16 - i // 2, 6)
    for y in range(24):
        for x in range(26, 42):
            d = math.hypot(x - 32.5, y - 17.5)
            if d < 5.6: t[y][x] = 5 if d > 4 or abs(x - 32.5) < .8 or abs(y - 17.5) < .8 else 4
    fl(50, 6, 70, 19, 9); fl(50, 6, 70, 7, 3)
    for k in (54, 60, 66): fl(k, 6, k + 1, 19, 8)
    fl(56, 9, 65, 15, 8); fl(58, 11, 63, 13, 10); fl(60, 2, 61, 6, 7); fl(60, 2, 67, 3, 7)
    for y in range(24):
        for x in range(127, 0, -1):
            if t[y][x] == 0 and x < 74 and y and t[y - 1][x - 1] not in (0, 2): t[y][x] = 2
    return t
for y, z in enumerate(werkzeuge()):
    for x_ in range(128): seite[54 + y][x_] = z[x_]

# --- Grosse Schrift: 5x7 dreifach mit gerundeten Schraegen (Scale3x), Verlauf und Rand. Zelle 16x22 ----------------------------
def dreifach(g, eckig=0):
    h, w = len(g), len(g[0]); p = lambda y, x: g[y][x] if 0 <= y < h and 0 <= x < w else 0; a = neu(3 * w, 3 * h)
    for y in range(h):
        for x in range(w):
            A, B, C, D, E, F, G, H, I = (p(y + j, x + i) for j in (-1, 0, 1) for i in (-1, 0, 1)); q = [E] * 9
            if B != H and D != F:
                if D == B: q[0] = D
                if (D == B and E != C) or (B == F and E != A): q[1] = B
                if B == F: q[2] = F
                if (D == B and E != G) or (D == H and E != A): q[3] = D
                if (B == F and E != I) or (H == F and E != C): q[5] = F
                if D == H: q[6] = D
                if (D == H and E != I) or (H == F and E != G): q[7] = H
                if H == F: q[8] = F
            for i in range(9): a[3 * y + i // 3][3 * x + i % 3] = q[i] or (E if eckig and x == 0 and y in (0, h - 1) else 0)
    return a
GROSS = "ABCDEFGHIJKLMNOPQRSTUVWXYZÄÖÜ!?0123456789%.'€"
def raster(z): return [[v >> (4 - x) & 1 for x in range(5)] for v in (list(bytes.fromhex(S[z])) if z in S else [int(UML[z][:2], 16)] + list(bytes.fromhex(UML[z]))[2:])]
gross_nr = {}
FLACH = {'Ä': [14, 17, 31, 17, 17], 'Ö': [14, 17, 17, 17, 14], 'Ü': [17, 17, 17, 17, 14]}      # fuenf Reihen: Darueber bleibt Platz fuer Punkte, die man sieht
for i, z in enumerate(GROSS):
    ox, oy = i % 8 * 16, 78 + i // 8 * 22; g = dreifach(raster(z), z in 'BDPREFLKHMN'); gross_nr[z] = i
    if z in FLACH: g = [[int(y < 4 and (2 <= x < 6 or 9 <= x < 13)) for x in range(15)] for y in range(6)] + dreifach([[v >> (4 - x) & 1 for x in range(5)] for v in FLACH[z]])
    for y in range(len(g)):
        for x in range(15):
            if g[y][x]: seite[oy + y][ox + x] = 1 if y < 5 else 3 if y < 10 else 4 if y < 15 else 5
    for y in range(21, 0, -1):
        for x in range(15, 0, -1):
            if seite[oy + y][ox + x] == 0 and 0 < seite[oy + y - 1][ox + x - 1] != 2: seite[oy + y][ox + x] = 2

# --- Seite 2 (256x256): Schriftzug, Sand, Flammen, Band -----------------------------------------------------------------------
s2 = neu(256, 256)
def dick(z, w, h=29):
    """Breiter Buchstabe nur fuer den Schriftzug: Staemme gut ein Drittel der Breite, Balken 8 Punkte"""
    m = neu(w, h); s = w * 9 // 25; r = w - s
    def fl(x0, y0, x1, y1):
        for y in range(y0, y1):
            for x in range(max(0, x0), min(w, x1)): m[y][x] = 1
    if z in 'OAUPKL': fl(0, 0, s, h)
    if z in 'OAU': fl(r, 0, w, h)
    if z in 'OAPT': fl(0, 0, w, 8)
    if z in 'OU': fl(0, h - 8, w, h)
    if z == 'A': fl(0, 14, w, 20)
    if z == 'P': fl(r, 0, w, 20); fl(0, 13, w, 20)
    if z == 'L': fl(0, h - 8, w - 2, h)
    if z == 'T': fl((w - s - 1) // 2, 0, (w + s + 1) // 2, h)
    if z == 'K':
        for y in range(h): k = abs(y - 14); x0 = s - 3 + k * (r - s + 3) // 14; fl(x0, y, x0 + s + 1, y + 1)
    for y in range(h):                                           # abgeschraegte Ecken
        for x in range(w):
            q, u = w - 1 - x, h - 1 - y
            if z in 'OA' and min(x, q) + y < 4 or z in 'OU' and min(x, q) + u < 4 or z == 'P' and y < 20 and q + min(y, 19 - y) < 4: m[y][x] = 0
    return m
def schriftzug():
    """Zwei Zeilen Mauerwerk: TOTAL steht noch, durch KAPUTT laeuft ein Riss. Was darunter liegt, sitzt tiefer und verdreht, das letzte T kippt."""
    B, H = 256, 72; maske = neu(B, H); ORT = []
    for wort, y0, w in (("TOTAL", 1, 46), ("KAPUTT", 33, 38)):
        for i, z in enumerate(wort):
            x0 = 6 + i * (w + 3); ORT.append((x0, y0, w))
            for y, zeile in enumerate(dick(z, w)):
                for x, v in enumerate(zeile): maske[y0 + y][x0 + x] |= v
    riss = []; y = 54.; r = random.Random(9)
    for x in range(B): y += r.choice((-1.2, -.6, 0, .5, 1.1)) + (53 - y) * .05 + (3 if x % 41 == 40 else 0) * r.choice((-1, 1)); y = klemm(y, 49, 57); riss.append(y)
    t = neu(B, H)
    def legen(x0, y0, w, dx, dy, dreh, unten, gilt):             # ein Stueck eines Buchstabens versetzt und gedreht ins Bild
        cx, cy = x0 + w // 2, y0 + 20
        for yy in range(max(0, y0 - 3), min(H, y0 + 40)):
            for xx in range(max(0, x0 - 5), min(B, x0 + w + 6)):
                u = (xx - dx - cx) * math.cos(dreh) + (yy - dy - cy) * math.sin(dreh) + cx; v = -(xx - dx - cx) * math.sin(dreh) + (yy - dy - cy) * math.cos(dreh) + cy; u, v = int(round(u)), int(round(v))
                if x0 <= u < x0 + w and y0 <= v < y0 + 29 and maske[v][u] and gilt(u, v): t[yy][xx] = (v, u - x0, unten)
    for i, (x0, y0, w) in enumerate(ORT):
        if i < 5: legen(x0, y0, w, 0, 0, 0, 0, lambda u, v: 1); continue
        i -= 5; legen(x0, y0, w, 0, 0, 0, 0, lambda u, v: v < riss[u])
        legen(x0, y0, w, (-2, -1, 1, -1, 1, 3)[i], (4, 6, 4, 6, 5, 6)[i], (-.04, .05, -.06, .05, -.1, .3)[i], 1, lambda u, v: v > riss[u] + 1.2)
    a = neu(B, H); an = lambda y, x: 0 <= y < H and 0 <= x < B and t[y][x]
    for y in range(H):
        for x in range(B):
            q = t[y][x]
            if not q:
                if any(an(y + j, x + i) for j in (-1, 0, 1) for i in (-1, 0, 1)): a[y][x] = 1
                elif an(y - 2, x - 2) or an(y - 3, x - 2) or an(y - 3, x - 3): a[y][x] = 2
                continue
            v, u, unten = q; reihe = v // 5; fuge = v % 5 == 4 or (u + (4 if reihe % 2 else 0)) % 9 == 8; ton = 3 + (v // 13 if v < 33 else 2 + (v - 33) // 8) + ((reihe * 7 + (u + (4 if reihe % 2 else 0)) // 9 * 5) % 3 == 0)
            f = 10 if fuge else min(8, ton)
            if v % 5 == 0 and not fuge: f = max(3, f - 1)
            if not an(y - 1, x) and not fuge: f = 9
            if (not unten and v > 32 and y > riss[x] - 3) or (unten and v < riss[min(B - 1, x)] + 3.4): f = 12 if R.random() < .55 else 13    # Glut an der Bruchkante
            a[y][x] = f
    for _ in range(46):                                          # Brocken unter dem Riss
        x, y = R.randrange(6, 250), R.randrange(58, 71); w = R.choice((1, 2, 2, 3))
        for j in range(w):
            for i in range(w):
                if y + j < H and a[y + j][x + i] in (0, 2): a[y + j][x + i] = R.choice((5, 6, 7, 10))
    return a
for y, z in enumerate(schriftzug()): s2[y] = z
def sand():                                                      # 64x64: oben links Flaeche, rechts daneben Kante (ausgefranst nach oben), unten Ecke (nach oben links)
    t = neu(96, 32); r = random.Random(3); g = [[r.random() for _ in range(9)] for _ in range(9)]
    def an(x, y): x, y = x / 8 % 8, y / 8 % 8; i, j = int(x), int(y); u, v = x - i, y - j; q = lambda a, b: g[b % 4][a % 4]; return (q(i, j) * (1 - u) + q(i + 1, j) * u) * (1 - v) + (q(i, j + 1) * (1 - u) + q(i + 1, j + 1) * u) * v
    for y in range(32):
        for x in range(96):
            xx = x % 32; w = an(xx * 1.0, y * 1.0); wl = math.sin((y + 2.2 * math.sin(xx * math.tau / 32)) * math.tau / 8); f = 3 + int(klemm(w * 4 + wl * 1.3 + r.random() * 1.4, 0, 5.9))
            kante = 32
            if x >= 64: kante = math.hypot(32 - xx, 32 - y); kante = 29 - kante + 3 * w
            elif x >= 32: kante = y - 3 + 5 * w - 2 * math.sin(xx * math.tau / 16)
            d = kante / 7; t[y][x] = f if d >= 1 or r.random() < d else 0
    return t
for y, z in enumerate(sand()): s2[72 + y][0:96] = z
def flamme(n):                                                   # 32x48, vier Bilder, zum Dazuzaehlen
    t = neu(32, 48); r = random.Random(40 + n); ph = n * math.tau / 4
    for y in range(48):
        h = (47 - y) / 47
        for x in range(32):
            m = 15.5 + 3.5 * h * math.sin(h * 7 - ph) + 1.6 * h * math.sin(h * 15 + ph * 2); b = 11.5 * (1 - h) ** .62 * (min(1, h * 7 + .45)) * (.86 + .14 * math.sin(h * 11 + ph)); d = abs(x - m) / max(.6, b)
            t[y][x] = int(klemm((1 - d * d) * (15.5 - 7 * h) + r.random() * 1.2 - .6, 0, 15)) if d < 1 else 0
            if h > .55 and r.random() < (h - .55) * 1.1: t[y][x] = t[y][x] // 2
    return t
for n in range(4):
    for y, z in enumerate(flamme(n)): s2[72 + y][96 + 32 * n:128 + 32 * n] = z
for y in range(8):                                               # Absperrband 32x8, schraeg gestreift; Pfosten 8x32 daneben
    for x in range(32): s2[104 + y][x] = 11 if y in (0, 7) else (9 if (x + y) % 16 < 8 else 10)
for y in range(32):
    for x in range(8): s2[112 + y][x] = 0 if x < 2 or x > 5 or (y > 28 and 0) else (1 if x == 2 else 12 if y % 12 < 6 else 9) if y < 30 else 13

# --- Paletten -------------------------------------------------------------------------------------------------------------------
def pal(*c, stp=()): return [0 if i == 0 else f15(v) | (0x8000 if i in stp else 0) for i, v in enumerate((0,) + c)] + [0] * (15 - len(c))
P = []
P += pal((255, 252, 244), (14, 10, 18), (46, 44, 58), (150, 150, 168), (110, 170, 255), (255, 92, 84), (255, 130, 210), (96, 226, 160), (255, 244, 170), (255, 204, 66), (150, 84, 16), (126, 122, 136), (56, 54, 66))      # Schrift und Zeichen
P += pal((255, 250, 226), (16, 10, 18), (255, 226, 160), (255, 190, 104), (240, 144, 70))                                                                   # grosse Schrift, warm
P += pal((250, 252, 255), (16, 10, 18), (214, 222, 236), (176, 188, 210), (136, 150, 180))                                                                  # grosse Schrift, kuehl
P += pal((18, 10, 20), (28, 16, 34), (255, 238, 206), (250, 218, 176), (240, 192, 144), (224, 164, 118), (204, 136, 98), (180, 110, 84), (255, 252, 236), (186, 128, 98), (90, 50, 50), (255, 150, 50), (255, 214, 96))     # Schriftzug
P += pal((0, 0, 0), (0, 0, 0), (178, 142, 90), (196, 158, 102), (212, 174, 114), (226, 190, 128), (238, 206, 146), (248, 222, 168), (240, 236, 228), (214, 52, 44), (120, 40, 40), (206, 48, 42), (70, 62, 62))             # Sand und Band
P += [0] + [0x8000 | f15((40 + i * 17, 6 + i * i * .92, max(0, i - 8) ** 2 * 3.0)) for i in range(1, 16)]                                                     # Flamme
P += pal((255, 250, 236), (20, 14, 20), (236, 210, 168), (166, 112, 62), (112, 70, 40), (226, 230, 238), (150, 156, 170), (60, 62, 74), (200, 66, 48), (255, 214, 90))      # Werkzeuge

# --- Texte ----------------------------------------------------------------------------------------------------------------------
nr = {z: i + 1 for i, z in enumerate(ALLE)}; tab = list(zeichen); LEER = 0
SYM = ['TUN', 'ZUEND', 'WERKZEUG', 'STUFE', 'LAST', 'L1', 'L2', 'R2', 'ZURUECK', 'START', 'STERN0', 'STERN1', 'HAUS']; symnr = {}
for s in SYM: tab.append(ZX[s]); symnr[s] = len(tab)
LEER, ZAHL = len(tab) + 1, len(tab) + 2
def kode(t):
    aus = []
    for m in re.finditer(r"\{(\w+)\}|(.)", t):
        if m[1] == 'N': aus.append(ZAHL)
        elif m[1] == 'DREHEN': aus += [symnr['L1'], symnr['L2']]
        elif m[1] == 'STERN': continue                            # Sterne malt die Anzeige selbst, voll oder leer
        elif m[1]: aus.append(symnr[m[1]])
        elif m[2] == ' ': aus.append(LEER)
        else: aus.append(nr[m[2]])
    while aus and aus[0] == LEER: aus.pop(0)
    return ''.join(f'\\{v:03o}' for v in aus)
zeilen = [z.split('\t') for z in (W / "spiel/texte/texte.tsv").read_text().splitlines()[1:] if z.strip()]
# Nur auf der PS1: Texte zu Dingen, die erst hier entstanden sind (gleicher Aufbau wie texte.tsv)
zeilen += [z.split('|') for z in ('hilf.neigen|Spielbild|24|{R2} NEIGEN, NÄHE|{R2} TILT, ZOOM', 'mel.lose|Spielbild|40|LOSE! SCHLAG IHM DIE FÜSSE WEG|LOOSE! KNOCK OUT ITS FEET',
    'karte.gut|Ergebnis|24|GESPEICHERT|SAVED', 'karte.keine|Ergebnis|24|KEINE SPEICHERKARTE|NO MEMORY CARD', 'karte.voll|Ergebnis|24|SPEICHERKARTE VOLL|MEMORY CARD FULL', 'karte.fehler|Ergebnis|24|SPEICHERN MISSLUNGEN|SAVING FAILED',
    'mel.nichts|Spielbild|24|NICHTS ZURÜCKZUNEHMEN|NOTHING TO UNDO', 'mel.band|Spielbild|24|ABSPERRBAND GERISSEN!|SITE TAPE TORN!', 'erg.band|Ergebnis|18|BAND GERISSEN|TAPE TORN',
    'erg.offen|Ergebnis|18|{ZUEND} WEITERSPIELEN|{ZUEND} KEEP GOING', 'hilf.band|Pause|24|SCHUTT BLEIBT IM BAND|KEEP RUBBLE IN TAPE')]
# Level 9 bis 12 direkt hinter Level 8 (bild.c zaehlt ab T_L1_NAME), dieselben Worte wie auf dem SNES
if not any(z[0] == 'l9.name' for z in zeilen):
    i = next(i for i, z in enumerate(zeilen) if z[0] == 'l8.tipp') + 1
    zeilen[i:i] = [z.split('|') for z in ('l9.name|Levelwahl|22|DIE BRÜCKE|THE BRIDGE', 'l9.satz|Levelwahl|30|DIE TÜRME HALTEN SIE IM LOT.|THE TOWERS KEEP IT BALANCED.', 'l9.tipp|nach 2 Fehlversuchen|30|NIMM EINEN GANZEN TURM WEG.|TAKE AWAY ONE WHOLE TOWER.',
        'l10.name|Levelwahl|22|DER WASSERTURM|THE WATER TOWER', 'l10.satz|Levelwahl|30|ER FÄLLT IMMER. ABER WOHIN?|IT ALWAYS FALLS. BUT WHERE?', 'l10.tipp|nach 2 Fehlversuchen|30|NUR ÜBER ECK IST PLATZ.|ONLY THE CORNER IS CLEAR.',
        'l11.name|Levelwahl|22|DIE KIRCHE|THE CHURCH', 'l11.satz|Levelwahl|30|DER TURM IST DEIN HAMMER.|THE TOWER IS YOUR HAMMER.', 'l11.tipp|nach 2 Fehlversuchen|30|TURMFUSS ZUM SCHIFF HIN WEG.|BLAST ITS FOOT BY THE NAVE.',
        'l12.name|Levelwahl|22|DAS SILO|THE SILO', 'l12.satz|Levelwahl|30|NUR EINE ZELLE IST VOLL.|ONLY ONE CELL IS FULL.', 'l12.tipp|nach 2 Fehlversuchen|30|SPRENG UNTER DER VOLLEN.|BLAST UNDER THE FULL ONE.')]
    for z in zeilen:
        if z[0] == 'erg.alle': z[3], z[4] = z[3].replace('24', '36'), z[4].replace('24', '36')
# „Zu weit weg“ schickte Anfaenger zum Heranfahren, wenn das Kreuz nur auf Sand oder Himmel stand
for z in zeilen:
    if z[0] == 'mel.zuweit': z[3:5] = ['DA IST KEIN BLOCK', 'NO BLOCK THERE']
# Level 6 lehrt mit dem Betonfuss etwas anderes als der alte Satz (wie auf dem N64)
for z in zeilen:
    if z[0] == 'l6.satz': z[3:5] = ['GEGENÜBER LADEN ODER STAFFELN.', 'LOAD OPPOSITE SIDES OR STAGGER.']
# Der endgueltige Name. texte.tsv gehoert allen Konsolen und traegt noch den Arbeitstitel
for z in zeilen:
    if z[0] == 'titel.name': z[3:5] = ['TOTAL KAPUTT'] * 2
# Schadensmodus, zu zweit, Begehen (modi.h). sh.n.*: Reihenfolge wie SN_* in schaden.h
zeilen += [z.split('|') for z in (
    'menue.schaden|Menü|16|SCHADEN|DAMAGE', 'menue.zwei|Menü|16|ZU ZWEIT|TWO PLAYERS', 'menue.innen|Menü|16|BEGEHEN|WALK IN',
    'sh.k0.name|Kartenwahl|22|DER MARKTPLATZ|MARKET SQUARE', 'sh.k0.satz|Kartenwahl|38|WER NACH BEIDEN SEITEN WIRFT, ERBT.|DROP IT BOTH WAYS TO CASH IN.',
    'sh.k1.name|Kartenwahl|22|DER HAFEN|THE HARBOR', 'sh.k1.satz|Kartenwahl|38|DER KRAN REICHT WEIT. NUR WOHIN?|THE CRANE REACHES FAR. WHERE TO?',
    'sh.kopf|Kartenwahl|38|WENIG LADUNG, VIEL SCHADEN|FEW CHARGES, MUCH DAMAGE', 'sh.holen|Planung|20|ZU HOLEN|UP FOR GRABS', 'sh.best|Planung|20|BESTWERT|BEST',
    'sh.ladungen|Planung|20|LADUNGEN|CHARGES', 'sh.legen|Planung|20|{TUN} LEGEN|{TUN} PLACE', 'sh.stufe|Planung|20|{STUFE} ZÜNDSTUFE {N}|{STUFE} DELAY {N}', 'sh.zuenden|Planung|20|{ZUEND} ZÜNDEN|{ZUEND} IGNITE',
    'sh.seite|Planung|20|{WERKZEUG} RÜCKSEITE|{WERKZEUG} FAR SIDE', 'sh.weg|Planung|20|{ZURUECK} WEG|{ZURUECK} UNDO', 'sh.drehen|Planung|20|{L1}{L2} DREHEN|{L1}{L2} TURN', 'sh.leer|Meldung|30|ALLE LADUNGEN LIEGEN|NO CHARGES LEFT',
    'sh.nichthier|Meldung|30|NUR AM MARKIERTEN TURM|ONLY ON THE MARKED TOWER', 'sh.kette|Lauf|16|KETTE|CHAIN', 'sh.lunte|Lauf|24|LUNTE BRENNT!|FUSE IS LIT!', 'sh.total|Lauf|20|TOTALSCHADEN|WRITTEN OFF', 'sh.auslauf|Lauf|20|WASSER MARSCH!|FLOOD!',
    'sh.rechnung|Rechnung|16|RECHNUNG|THE BILL', 'sh.summe|Rechnung|16|SUMME|TOTAL', 'sh.neu|Rechnung|20|NEUER BESTWERT!|NEW BEST!', 'sh.nochmal|Rechnung|18|{TUN} NOCHMAL|{TUN} RETRY', 'sh.wdh|Rechnung|18|{STUFE} ZEITLUPE|{STUFE} REPLAY', 'sh.karten|Rechnung|18|{ZUEND} KARTEN|{ZUEND} MAPS',
    'sh.wiederholung|Lauf|18|WIEDERHOLUNG|REPLAY', 'sh.g0|Rechnung|12|TRÜMMER|DEBRIS', 'sh.g1|Rechnung|12|FEUER|FIRE', 'sh.g2|Rechnung|12|EXPLOSION|EXPLOSION', 'sh.g3|Rechnung|12|WASSER|WATER', 'sh.mal|Rechnung|6|{N}X|{N}X',
    'zw.kopf|Hauswahl|38|WER ES UMWIRFT, GEWINNT|WHOEVER TOPPLES IT WINS', 'zw.regel1|Hauswahl|40|ABWECHSELND GENAU EINE HANDLUNG.|TAKE TURNS: ONE ACTION EACH.', 'zw.regel2|Hauswahl|40|ZWEI SIEGE GEWINNEN DIE PARTIE.|TWO ROUND WINS TAKE THE MATCH.', 'zw.regel3|Hauswahl|40|EIN PAD WEITERGEBEN ODER ZWEI PADS.|PASS ONE PAD OR USE TWO.',
    'zw.spieler|Spielbild|16|SPIELER {N}|PLAYER {N}', 'zw.dran|Spielbild|20|IST DRAN|IT IS YOUR TURN', 'zw.wirkt|Spielbild|24|HÄLT ES NOCH?|WILL IT HOLD?', 'zw.hoch|Meldung|36|DER HAMMER REICHT NUR BIS HIER UNTEN|THE HAMMER ONLY REACHES DOWN HERE', 'zw.nachbar|Meldung|36|NICHT DAS NACHBARHAUS|NOT THE NEIGHBOR', 'zw.zwang|Meldung|30|ZEIT UM! DER HAMMER SCHLÄGT ZU|TIME UP! THE HAMMER STRIKES', 'zw.haelt|Meldung|24|ES STEHT NOCH!|STILL STANDING!', 'zw.zeit|Spielbild|10|{N} S|{N} S',
    'zw.runde|Ergebnis|24|GEWINNT RUNDE {N}|WINS ROUND {N}', 'zw.partie|Ergebnis|24|GEWINNT DIE PARTIE|WINS THE MATCH', 'zw.remis|Ergebnis|24|UNENTSCHIEDEN|DRAW', 'zw.weiter|Ergebnis|24|{TUN} NÄCHSTE RUNDE|{TUN} NEXT ROUND', 'zw.revanche|Ergebnis|24|{TUN} REVANCHE|{TUN} REMATCH', 'zw.haus|Ergebnis|24|{ZUEND} ANDERES HAUS|{ZUEND} OTHER HOUSE', 'zw.stand|Ergebnis|20|NACH {N} ZÜGEN|AFTER {N} TURNS', 'zw.regel|Spielbild|30|EIN ZUG: {TUN}  WERKZEUG: {WERKZEUG}|ONE MOVE: {TUN}  TOOL: {WERKZEUG}',
    'in.k0.name|Hauswahl|22|DER KIOSK|THE KIOSK', 'in.k0.satz|Hauswahl|38|VIER PFEILER TRAGEN DAS DACH.|FOUR PILLARS CARRY THE ROOF.', 'in.k1.name|Hauswahl|22|DAS KONTOR|THE OFFICE', 'in.k1.satz|Hauswahl|38|DER FLUR TRÄGT MEHR, ALS ER ZEIGT.|THE HALLWAY HOLDS MORE THAN IT SHOWS.', 'in.k2.name|Hauswahl|22|DER AUSSICHTSTURM|THE LOOKOUT TOWER', 'in.k2.satz|Hauswahl|38|EINE LADUNG. SUCH DIE STELLE.|ONE CHARGE. FIND THE SPOT.',
    'in.kopf|Hauswahl|24|NOCH NIE BETRETEN|NEVER ENTERED', 'in.best|Hauswahl|20|BESTZEIT {N} S|BEST TIME {N} S', 'in.zeit|Ergebnis|20|ZEIT {N} S|TIME {N} S', 'in.verschuettet|Ergebnis|20|VERSCHÜTTET|BURIED', 'in.nah|Ergebnis|20|ZU NAH DRAN|TOO CLOSE', 'in.deckung|Ergebnis|18|IN DECKUNG|IN COVER',
    'in.weit|Meldung|24|ZU WEIT WEG|TOO FAR AWAY', 'in.raus|Spielbild|24|RAUS HIER!|GET OUT!', 'in.gut|Spielbild|24|HINTER DEN SÄCKEN|BEHIND THE BAGS', 'in.lauf|Spielbild|24|HINTER DIE SÄCKE!|GET BEHIND THE BAGS!', 'in.knarrt|Spielbild|28|ES KNARRT ÜBER DIR!|IT CREAKS ABOVE YOU!',
    'in.schlag|Spielbild|20|{TUN} SCHLAGEN|{TUN} STRIKE', 'in.geh|Spielbild|24|GEH NÄHER AN DIE WAND|STEP CLOSER TO A WALL', 'in.lunte|Spielbild|30|{ZUEND} LUNTE, DANN RAUS!|{ZUEND} FUSE, THEN RUN!', 'in.h1|Pause|24|KREUZ: GEHEN, DREHEN|D-PAD: WALK, TURN', 'in.h2|Pause|24|{L1}{L2} SEITWÄRTS|{L1}{L2} SIDESTEP', 'in.h3|Pause|24|{R2} + KREUZ: BLICKEN|{R2} + D-PAD: LOOK', 'in.h4|Pause|24|{TUN} LADUNG, SCHLAG|{TUN} CHARGE, STRIKE', 'in.h5|Pause|24|{LAST} LAST ZEIGEN|{LAST} SHOW LOAD',
    'sh.n0|Rechnung|16|TURM|TOWER', 'sh.n1|Rechnung|16|KAUFHAUS|DEPT. STORE', 'sh.n2|Rechnung|16|SCHAUFENSTER|SHOP WINDOWS', 'sh.n3|Rechnung|16|GASTANK|GAS TANK', 'sh.n4|Rechnung|16|WASSERTANK|WATER TANK', 'sh.n5|Rechnung|16|WASSERTURM|WATER TOWER', 'sh.n6|Rechnung|16|TANKWAGEN|FUEL TRUCK', 'sh.n7|Rechnung|16|SPORTWAGEN|SPORTS CAR',
    'sh.n8|Rechnung|16|BAUWAGEN|SITE TRAILER', 'sh.n9|Rechnung|16|ÖLTANK|OIL TANK', 'sh.n10|Rechnung|16|ROHRLEITUNG|PIPELINE', 'sh.n11|Rechnung|16|STAPLER|FORKLIFT', 'sh.n12|Rechnung|16|LAGERHAUS|WAREHOUSE', 'sh.n13|Rechnung|16|KRAN|CRANE', 'sh.n14|Rechnung|16|AUSLEGER|CRANE BOOM', 'sh.n15|Rechnung|16|LEUCHTTURM|LIGHTHOUSE',
    'sh.n16|Rechnung|16|GLASPAVILLON|GLASS HOUSE', 'sh.n17|Rechnung|16|HAFENAMT|PORT OFFICE')]
def main():
    a = "#include <stdint.h>\n" + feld('b_schrift2', 'uint16_t', pack4(seite)) + feld('b_seite2', 'uint16_t', pack4(s2[:144])) + feld('p_anzeige', 'uint16_t', P)
    a += f"enum {{ Z_LEER={LEER}, Z_ZAHL={ZAHL}, " + ', '.join(f'Z_{s}={symnr[s]}' for s in SYM) + f", Z_NULL={nr['0']}, Z_PROZENT={nr['%']}, Z_STRICH={nr['/']}, Z_PUNKT={nr['.']}, Z_PLUS={nr['+']}, Z_EURO={nr['€']}, Z_X={nr['X']} }};\n"
    a += feld('z_ort', 'uint8_t', [0, 0, 0] + [v for t in tab for v in t])
    a += feld('gross_nr', 'uint8_t', [255] + [gross_nr.get(z, 255) for z in ALLE])
    open(sys.argv[1], 'w').write(a)
    t = "/* Erzeugt von anzeige.py aus spiel/texte/texte.tsv */\n#ifndef TEXTE_H\n#define TEXTE_H\nenum {" + ', '.join('T_' + z[0].upper().replace('.', '_') for z in zeilen) + ", T_ANZAHL };\nextern const char *const TEXTE[2][T_ANZAHL]; extern const char FRAGE_OK[];\n#endif\n"
    open(sys.argv[2], 'w').write(t)
    open(sys.argv[3], 'w').write('#include "texte.h"\nconst char *const TEXTE[2][T_ANZAHL] = {' + ',\n'.join('{' + ', '.join(f'"{kode(z[k])}"' for z in zeilen) + '}' for k in (3, 4)) + '};\n'
        # Ausserhalb der Tabelle: Eine Zeile mehr aendert die Indexrechnung in jedem Modul und verschiebt allen heissen Code (Kontor 105 statt 98 %)
        + f'const char FRAGE_OK[] = "{kode("{TUN} OK")}";\n')
    if len(sys.argv) > 4: vorschau(sys.argv[4])
def vorschau(p):
    import struct, zlib
    def bild(t, x0, y0, w, h, q, aus, ax, ay, m=2):
        for y in range(h):
            for x in range(w):
                v = P[q * 16 + t[y0 + y][x0 + x]]; c = ((v & 31) * 8, (v >> 5 & 31) * 8, (v >> 10 & 31) * 8) if v else (70, 84, 96)
                for j in range(m):
                    for i in range(m): aus[ay + y * m + j][ax + x * m + i] = c
    aus = [[(30, 30, 36)] * 1030 for _ in range(900)]
    bild(seite, 0, 0, 128, 54, 0, aus, 0, 0, 4); bild(seite, 0, 54, 128, 24, 6, aus, 0, 220, 4); bild(seite, 0, 78, 128, 132, 1, aus, 516, 0, 4); bild(seite, 0, 214, 64, 24, 0, aus, 0, 320, 4)
    bild(s2, 0, 0, 256, 72, 3, aus, 0, 540, 2); bild(s2, 0, 72, 96, 32, 4, aus, 520, 540, 2); bild(s2, 96, 72, 128, 48, 5, aus, 720, 540, 2); bild(s2, 0, 104, 32, 40, 4, aus, 520, 620, 3)
    roh = b''.join(b'\0' + bytes(v for c in z for v in c) for z in aus); t = lambda n, d: struct.pack('>I', len(d)) + n + d + struct.pack('>I', zlib.crc32(n + d))
    open(p, 'wb').write(b'\x89PNG\r\n\x1a\n' + t(b'IHDR', struct.pack('>2I5B', 1030, 900, 8, 2, 0, 0, 0)) + t(b'IDAT', zlib.compress(roh)) + t(b'IEND', b''))
main()
