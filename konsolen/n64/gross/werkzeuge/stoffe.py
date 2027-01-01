#!/usr/bin/env python3
"""Erzeugt alle Texturen der Beweis-ROM als C-Datei (stoffe_daten.h). Nur Standardbibliothek, fester Zufall.
Aufruf: python3 stoffe.py [vorschau.png [teilchen.pgm]]"""
import math, random, struct, sys, zlib
from pathlib import Path

N = 32  # Punkte je Kachel, 2x2 Bloecke
NAMEN = "ZIEGEL ZBRUCH PUTZ BETON BBRUCH TAPETE1 TAPETE2 TAPETE3 DECKE DIELEN HOLZ HBRUCH FENSTER DACH SCHUTT PFLASTER GRAS ASPHALT LADEN SAND BAND SCHERBE WAND SOCKEL PUTZLOCH ZIEGELF FLIESEN TREPPE KLARGLAS".split()


def rauschen(seed, felder):
    """Kachelbares weiches Rauschen, Werte -1 bis 1."""
    z = random.Random(seed)
    g = [[z.uniform(-1, 1) for _ in range(felder)] for _ in range(felder)]

    def f(x, y):
        x = x / N * felder; y = y / N * felder
        x0, y0 = math.floor(x), math.floor(y); fx, fy = x - x0, y - y0
        fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy)
        h = lambda i, j: g[j % felder][i % felder]
        a = h(x0, y0) * (1 - fx) + h(x0 + 1, y0) * fx
        b = h(x0, y0 + 1) * (1 - fx) + h(x0 + 1, y0 + 1) * fx
        return a * (1 - fy) + b * fy
    return f


def mal(c, h): return tuple(v * h for v in c)
def misch(a, b, t): return tuple(p * (1 - t) + q * t for p, q in zip(a, b))


def verband(x, y, reihen, spalten):
    """Mauerverband: liefert (Reihe, Stein, Abstand links, oben, rechts, unten)."""
    r = max(i for i, v in enumerate(reihen) if v <= y)
    oben, unten = reihen[r], (reihen + [N])[r + 1]
    vx = (x + (spalten[1] // 2 if r & 1 else 0)) % N
    s = max(i for i, v in enumerate(spalten) if v <= vx)
    li, re = spalten[s], (spalten + [N])[s + 1]
    return r, s, vx - li, y - oben, re - 1 - vx, unten - 1 - y


def ziegel(x, y):
    r, s, l, o, re, u = verband(x, y, [0, 5, 11, 16, 21, 27], [0, 11, 21])
    if l == 0 or o == 0: return mal((196, 178, 156), 0.80 + 0.06 * n1(x, y))
    z = random.Random(r * 77 + s * 13 + 5); t = z.random()
    c = misch((206, 92, 62), (166, 66, 48), t) if t < .8 else (214, 122, 80)
    h = 1.0 + .10 * n2(x, y) + (.12 if o == 1 else 0) - (.16 if u == 0 else 0)
    return mal(c, h)


def zbruch(x, y):
    # Mauerkern: unregelmaessige Steine, viel Moertel, tiefe Schatten
    d = sorted((math.hypot((x - a + 16) % 32 - 16, ((y - b + 16) % 32 - 16) * 1.5), i) for i, (a, b) in enumerate(P_BRUCH))
    k = d[1][0] - d[0][0]; z = random.Random(d[0][1] * 31 + 3); t = z.random()
    if k < 1.3: return (92, 74, 66)
    c = misch((214, 104, 70), (150, 66, 48), t) if t < .72 else (206, 188, 166)
    return mal(c, .82 + .35 * z.random() + .14 * n2(x, y) + (.10 if (y - P_BRUCH[d[0][1]][1] + 16) % 32 < 16 else -.12))


def putz(x, y):
    c = misch((240, 208, 142), (226, 186, 118), .5 + .5 * n1(x, y))
    return mal(c, 1 + .05 * n2(x, y))


def beton(x, y):
    h = 1 + .07 * n1(x, y) + .05 * n2(x, y)
    if y in (0, 16): h *= .72
    if y in (1, 17): h *= 1.08
    if x == 0 or x == 31: h *= .84
    return mal((226, 214, 190), h)


def bbruch(x, y):
    h = .74 + .22 * n1(x, y) + .20 * n2(x, y)
    c = mal((190, 184, 174), h)
    for k, yy in enumerate((6, 22)):
        w = yy + round(1.3 * math.sin(x * .2 + k * 2))
        if y == w: c = (150, 78, 44)
        if y == w + 1: c = (70, 44, 34)
        if y == w - 1: c = mal(c, 1.1)
    return c


def tapete(grund, muster, art):
    def f(x, y):
        c = grund
        if art == 1:
            c = muster if (x % 8) in (0, 1, 2) else grund
            if x % 8 == 5: c = misch(grund, muster, .4)
        elif art == 2:
            u, v = x % 16 - 7.5, y % 16 - 7.5
            if (x // 16 + y // 16) & 1: pass
            if abs(u) + abs(v) < 4.5 and abs(u) + abs(v) > 1.5: c = muster
        else:
            if y % 16 in (3, 4) or (x + y // 16 * 8) % 16 in (7, 8) and y % 16 > 4: c = misch(grund, muster, .75)
        if y in (30, 31): c = (236, 226, 206)       # Leiste, Ende der Kachel
        return mal(c, 1 + .04 * n1(x, y))
    return f


def decke(x, y): return mal((238, 232, 218), 1 + .05 * n1(x, y) + .03 * n2(x, y))


def dielen(x, y):
    b = y // 8; z = random.Random(b * 7 + 1); fuge = int(z.random() * 32)
    h = .92 + .22 * z.random() + .10 * math.sin(x * .55 + 3 * n1(x, y * 3) + b * 2) + .05 * n2(x, y)
    if y % 8 == 0 or x == fuge: h *= .52
    return mal((206, 148, 88), h)


def holz(x, y):
    h = .84 + .20 * math.sin(y * 1.25 + 2.4 * n1(x * .6, y)) + .10 * n2(x, y)
    if y % 16 == 0: h *= .5
    if y % 16 == 1: h *= 1.2
    return mal((168, 112, 66), h)


def hbruch(x, y):
    z = random.Random(y * 5 + 2); h = .74 + .5 * z.random() + .12 * n2(x, y)
    if (x + int(z.random() * 30)) % 32 < 7: h *= .42
    return mal((196, 148, 98), h)


def fenster(x, y):
    """Leeres Haus: dunkle Scheibe, etwas Himmel spiegelt sich, kein Vorhang, kein Licht."""
    rahmen = (214, 206, 192)
    if x < 2 or x > 29 or y < 2 or y > 29: return mal(rahmen, .82 if x > 29 or y > 29 else 1)
    if x in (15, 16) or y in (12, 13): return mal(rahmen, .95 if y != 13 and x != 16 else .74)
    c = misch((70, 92, 122), (44, 46, 62), y / 31)
    if 0 <= (x + y * .7) % 22 < 4: c = misch(c, (206, 190, 196), .42)
    if x in (2, 17) or y in (2, 14): c = mal(c, .55)
    return c


def scherbe(x, y):
    """Zersprungene Scheibe: Rahmen steht noch, dahinter dunkel, am Rand haengen Zacken."""
    rahmen = (214, 206, 192)
    if x < 2 or x > 29 or y < 2 or y > 29: return mal(rahmen, .82 if x > 29 or y > 29 else 1)
    if x in (15, 16) and y > 9 or y in (12, 13) and x < 22: return mal(rahmen, .9 if y != 13 and x != 16 else .7)
    d = min(x - 2, 29 - x, y - 2, 29 - y); z = random.Random((x // 4 if min(y - 2, 29 - y) <= min(x - 2, 29 - x) else 50 + y // 4) * 7 + (1 if x > 15 else 0) + (3 if y > 15 else 0)); q = (x if min(y - 2, 29 - y) <= min(x - 2, 29 - x) else y) % 4
    zacke = z.random() * 8 - abs(q - 1.5) * 1.6
    if d < zacke: return misch((120, 150, 178), (226, 226, 230), .75 if d > zacke - 1.6 else .1)
    return mal((26, 22, 30), 1 + .3 * n2(x, y))


def laden(x, y):
    """Mit Brettern vernagelt: vier Bretter quer, dahinter dunkel."""
    b = y // 8; q = y % 8; z = random.Random(b * 5 + 40); schief = (x - 16) * (z.random() - .5) * .10
    q = q + schief
    if q < .9 or q >= 7.6: return (30, 26, 30)
    h = .84 + .22 * z.random() + .10 * math.sin(x * .5 + 2.2 * n1(x, y * 3) + b * 2) + .06 * n2(x, y)
    if q < 1.9: h *= 1.18
    if q > 6.7: h *= .68
    if x in (3, 4, 27, 28) and 3 <= q < 5: return (70, 60, 56)
    return mal((196, 156, 104), h)


def sand(x, y):
    """Sandbett: hell, geharkt."""
    h = 1 + .05 * n1(x, y) + .09 * n3(x, y) + .07 * math.sin((y + 1.6 * n1(x, y)) * math.pi / 4)
    return mal((246, 218, 158), h)


def band(x, y):
    """Absperrband, rot und weiss. Eine Kachel = zwei Bloecke lang, der Streifen fuellt sie ganz."""
    return mal((226, 48, 40) if (x + y) % 16 < 8 else (250, 246, 238), 1 if 2 < y < 30 else .8)


def dach(x, y):
    r = y // 8; vx = (x + (4 if r & 1 else 0)) % 8; o = y % 8
    z = random.Random((r * 11 + ((x + (4 if r & 1 else 0)) // 8) % 4) * 3 + 1)
    rund = abs(vx - 3.5) / 3.5
    if o > 7 - 2.2 * (1 - rund) and o == 7: pass
    h = .92 + .24 * z.random() - .30 * rund ** 3 + (.12 if o in (4, 5) else 0)
    if o == 0: h *= .48
    if o == 1: h *= .74
    if o == 7 and rund > .7: h *= .55
    return mal((186, 82, 60), h)


def schutt(x, y):
    d = sorted((math.hypot((x - a + 16) % 32 - 16, (y - b + 16) % 32 - 16), i) for i, (a, b) in enumerate(P_SCHUTT))
    k = d[1][0] - d[0][0]; z = random.Random(d[0][1] * 17 + 9); t = z.random()
    if k < .9: return (84, 72, 66)
    c = (198, 96, 66) if t < .45 else (206, 194, 176) if t < .8 else (170, 120, 76)
    a, b = P_SCHUTT[d[0][1]]
    return mal(c, .78 + .3 * z.random() + .02 * ((a - x + 16) % 32 - 16 + (b - y + 16) % 32 - 16) + .1 * n2(x, y))


# Innenraeume: eine Kachel = 1 Block = 0,5 m, doppelt so fein wie draussen, weil man davor steht
def wand(x, y):
    """Alter Kalkputz: Flecken, feine Poren, ein paar Kratzer."""
    h = 1 + .07 * n1(x, y) + .05 * n2(x, y) + .035 * n3(x, y)
    c = misch((228, 220, 198), (196, 178, 146), max(0, n1(x + 7, y + 3)) * .55)
    if (x * 5 + y * 3) % 97 < 2: h *= .88
    return mal(c, h)


def sockel(x, y):
    """Oelfarbe, graugruen, halbhoch gestrichen wie in Treppenhaeusern. Abgestossene Stellen."""
    h = 1 + .06 * n1(x, y) + .04 * n2(x, y) + .05 * n3(x, y)
    if n2(x + 3, y) > .55 and n1(x, y + 9) > .1: return mal((206, 196, 172), h)
    return mal((112, 142, 124), h)


def ziegelf(x, y):
    """Ziegel fuer nahe Flaechen: 2 Steine breit, 6 Lagen hoch je Block."""
    r, s, l, o, re, u = verband(x, y, [0, 5, 11, 16, 21, 27], [0, 16])
    if l == 0 or o == 0: return mal((186, 170, 150), .78 + .10 * n2(x, y))
    z = random.Random(r * 57 + s * 11 + 3); t = z.random()
    c = misch((196, 90, 62), (146, 60, 46), t) if t < .8 else (176, 112, 84)
    return mal(c, 1 + .13 * n3(x, y) + .07 * n2(x, y) + (.13 if o == 1 else 0) - (.17 if u == 0 or re == 0 else 0))


def putzloch(x, y):
    """Putz ist abgefallen, darunter Ziegel. Am Rand der Kachel wieder Putz, damit sie neben WAND passt."""
    d = math.hypot((x - 15.5) / 13.5, (y - 16) / 12) + .28 * n2(x, y) + .20 * n1(x + 5, y)
    if d > 1: return mal(wand(x, y), 1 if d > 1.12 else 1.10)
    if d > .86 and (y < 16 or x < 12): return (74, 58, 52)      # Schatten der Putzkante
    return mal(ziegelf(x, y), .92)


def fliesen(x, y):
    """Bodenfliesen 25 cm, zwei Farben, stumpf und fleckig."""
    a, b = x // 16, y // 16; q, r = x % 16, y % 16
    if q == 0 or r == 0: return mal((92, 84, 80), 1 + .1 * n2(x, y))
    c = (206, 194, 170) if (a + b) & 1 else (150, 92, 72)
    h = 1 + .08 * n1(x, y) + .07 * n3(x, y) + (.07 if r == 1 or q == 1 else 0) - (.07 if r == 15 or q == 15 else 0)
    return mal(c, h)


def treppe(x, y):
    """Zwei Holzstufen je Block: oben die Vorderkante hell, darunter der Schatten der Setzstufe."""
    q = y % 16; h = 1 + .10 * math.sin(x * .5 + 3 * n1(x, y * 2)) + .06 * n3(x, y)
    if q in (8, 9): h *= 1.22
    elif q > 9: h *= .46 + .02 * (q - 10)
    if abs(x - 16) < 7 and q < 9: h *= 1.08      # ausgetreten
    return mal((176, 122, 74), h)


def klarglas(x, y):
    """Fenster von innen: heller, blinder Himmel hinter schmutzigem Glas."""
    x2, y2 = x % 16, y % 16
    if x < 2 or x > 29 or y < 2 or y > 29 or x in (15, 16) or y in (12, 13): return mal((120, 104, 90), 1 if x != 16 and y != 13 else .7)
    return mal(misch((248, 214, 184), (214, 176, 176), y / 31), 1 - .10 * max(0, n1(x, y)) - .10 * max(0, n2(x, y)))


def pflaster(x, y):
    r, s, l, o, re, u = verband(x, y, [0, 8, 16, 24], [0, 8, 16, 24])
    if l == 0 or o == 0: return (112, 104, 100)
    z = random.Random(r * 9 + s * 4 + 2)
    return mal(misch((198, 188, 174), (170, 164, 160), z.random()), .92 + .14 * z.random() + .08 * n2(x, y) + (.06 if o == 1 else 0) - (.08 if u == 0 or re == 0 else 0))


def gras(x, y):
    return mal(misch((132, 156, 72), (96, 128, 58), .5 + .5 * n1(x, y)), 1 + .20 * n2(x, y) + .10 * n3(x, y))


def asphalt(x, y):
    return mal((122, 120, 124), 1 + .06 * n1(x, y) + .10 * n2(x, y))


n1, n2, n3 = rauschen(1, 4), rauschen(2, 16), rauschen(3, 32)
_z = random.Random(11); P_BRUCH = [(_z.uniform(0, 32), _z.uniform(0, 32)) for _ in range(20)]
_z = random.Random(12); P_SCHUTT = [(_z.uniform(0, 32), _z.uniform(0, 32)) for _ in range(34)]
FKT = dict(ZIEGEL=ziegel, ZBRUCH=zbruch, PUTZ=putz, BETON=beton, BBRUCH=bbruch,
           TAPETE1=tapete((176, 204, 224), (116, 154, 190), 1), TAPETE2=tapete((206, 216, 164), (142, 170, 108), 2),
           TAPETE3=tapete((240, 196, 168), (206, 120, 104), 3), DECKE=decke, DIELEN=dielen, HOLZ=holz, HBRUCH=hbruch,
           FENSTER=fenster, DACH=dach, SCHUTT=schutt, PFLASTER=pflaster, GRAS=gras, ASPHALT=asphalt, LADEN=laden, SAND=sand, BAND=band, SCHERBE=scherbe, WAND=wand, SOCKEL=sockel, PUTZLOCH=putzloch, ZIEGELF=ziegelf, FLIESEN=fliesen, TREPPE=treppe, KLARGLAS=klarglas)


import stoffe_kleid                              # Texturen der Kleider (kleid.c)
NAMEN += [n for n in stoffe_kleid.NEU if n not in NAMEN]; FKT = stoffe_kleid.NEU | FKT


def risse(name):
    """Wenige durchgehende Risse mit Aesten. Zwei Punkte breit, damit sie auch klein noch lesbar sind."""
    m = [[0] * N for _ in range(N)]
    if name in ("SCHUTT", "PFLASTER", "GRAS", "ASPHALT", "SAND", "BAND", "SCHERBE", "FLIESEN", "TREPPE") or name in stoffe_kleid.OHNE_RISSE: return m
    z = random.Random(sum(map(ord, name)))

    def lauf(x, y, w, laenge, breit):
        for i in range(laenge):
            for k in range(breit): m[int(y) % N][int(x + k) % N] = 1
            w += z.uniform(-.55, .55); x += math.cos(w); y += math.sin(w)
            if i in (9, 19) and breit > 1: lauf(x, y, w + z.choice((-1.1, 1.1)), 11, 1)
    lauf(z.uniform(0, 8), z.uniform(0, 32), .75, 36, 2)
    lauf(z.uniform(16, 32), z.uniform(0, 32), 2.2, 24, 2 if name != "FENSTER" else 1)
    return m


def c16(c, a):
    r, g, b = (max(0, min(255, v)) for v in c)
    return (int(r) >> 3) << 11 | (int(g) >> 3) << 6 | (int(b) >> 3) << 1 | a


def baum(x, y):
    """32x64, Alpha = Umriss"""
    z = random.Random(5); kugeln = [(16 + z.uniform(-9, 9), 21 + z.uniform(-15, 15), z.uniform(4.5, 8)) for _ in range(26)]
    best = None
    for a, b, r in kugeln:
        d = math.hypot(x - a, y - b) + 1.1 * n2(x, y)
        if d < r and abs(a - 16) + r < 16.5:
            h = .60 + .5 * ((a - x) * .55 + (b - y) * .8) / r - (y - 8) * .006
            best = h if best is None else max(best, h)
    if best is not None: return mal((120, 142, 62), max(.38, best) + .10 * n3(x % 32, y % 32)), 1
    if abs(x - 16) < 1.8 + max(0, y - 56) * .25 and y > 30: return mal((104, 78, 58), 1.1 - .12 * (x - 14)), 1
    return (90, 110, 50), 0


def main():
    aus = ["/* Erzeugt von stoffe.py, nicht von Hand aendern */", "#pragma once", "#include <stdint.h>",
           "enum { S_LEER, " + ", ".join("S_" + n for n in NAMEN) + ", STOFFE };"]
    bild = []
    voll = ["static const uint16_t stoff_gross[STOFFE][1024] __attribute__((aligned(16))) = {{0},"]
    klein = ["static const uint16_t stoff_klein[STOFFE][256] __attribute__((aligned(16))) = {{0},"]
    for n in NAMEN:
        p = [[tuple(max(0, min(255, v)) for v in FKT[n](x, y)) for x in range(N)] for y in range(N)]; r = risse(n)
        voll.append("{" + ",".join(hex(c16(p[y][x], r[y][x])) for y in range(N) for x in range(N)) + "},")
        kl = []
        for y in range(0, N, 2):
            for x in range(0, N, 2):
                q = [p[y + j][x + i] for j in (0, 1) for i in (0, 1)]
                kl.append(c16(tuple(sum(v[k] for v in q) / 4 for k in range(3)), int(sum(r[y + j][x + i] for j in (0, 1) for i in (0, 1)) >= 2)))
        klein.append("{" + ",".join(map(hex, kl)) + "},")
        bild.append((p, r))
    # Die Texturen liegen im ROM (rom:/kleid/stoffe.bin), je 1024 + 256 Punkte RGBA16. kleid.c laedt je Level nur, was es braucht
    zahl = lambda z: b"".join(struct.pack(">H", int(w, 16)) for w in z.strip("{},").split(","))
    Z = Path(__file__).parent / "../daten/kleid"; Z.mkdir(parents=True, exist_ok=True); (Z / "stoffe.bin").write_bytes(b"\0" * 2560 + b"".join(zahl(a) + zahl(b) for a, b in zip(voll[1:], klein[1:])))
    # Wolke und Flamme: je vier Formen nebeneinander, I8 128x32. tpx waehlt die Form ueber texOffset
    def ballen(seed):
        z = random.Random(seed); b = [(0, .05, .62)]
        for i in range(7):
            w = i * .9 + z.uniform(-.3, .3); d = z.uniform(.34, .56); b.append((math.cos(w) * d, math.sin(w) * d * .85, z.uniform(.26, .42)))
        return b
    BALLEN = [ballen(s) for s in (3, 8, 21, 34)]
    def wolke(k, x, y):
        if x in (0, 31) or y in (0, 31): return 0
        dx, dy = (x - 15.5) / 15.5, (y - 15.5) / 15.5; h = 0; q = 1
        for a, b, r in BALLEN[k]:
            v = max(0, 1 - ((dx - a) ** 2 + (dy - b) ** 2) / r ** 2); q *= 1 - min(1, v * 1.15)
        h = (1 - q) * (1 + .22 * n1(x + 9 * k, y) + .16 * n2(x + 5 * k, y)) * max(0, min(1, (1.02 - math.hypot(dx, dy)) * 4))
        return int(255 * max(0, min(1, h)) ** 1.25)
    ZUNGE = [[(random.Random(s * 9 + i).uniform(-.42, .42), random.Random(s * 9 + i + 5).uniform(.5, 1), random.Random(s * 9 + i + 3).uniform(.20, .34)) for i in range(4)] for s in (2, 5, 11, 17)]
    def flamme(k, x, y):
        if x in (0, 31) or y in (0, 31): return 0
        dx, u = (x - 15.5) / 15.5, 1 - y / 31.; h = 0
        for m, hoch, br in ZUNGE[k]:
            if u < hoch: t = u / hoch; b = br * (1.15 - t) ** .7 * min(1, .55 + t * 3); m2 = m * (1 - .5 * t) + .12 * math.sin(t * 5 + k * 2 + m * 9); h = max(h, (1 - abs(dx - m2) / b) * (1 - t ** 3) if abs(dx - m2) < b else 0)
        g = max(0, 1 - math.hypot(dx / .62, (u - .2) / .22)); h = max(h, g * .85) * min(1, u * 7) * (1 + .18 * n2(x + k * 7, y))
        return int(255 * min(1, h * 1.35))
    for name, f in (("wolke", wolke), ("flamme", flamme)):
        aus.append(f"static const uint8_t bild_{name}[4096] __attribute__((aligned(16))) = {{" + ",".join(str(f(k, x, y)) for y in range(N) for k in range(4) for x in range(N)) + "};")
    # Splitter: ein Ziegel 1 x 0,62 x 0,46, der sich ueberschlaegt. Acht Lagen zu 16x16, IA8
    def drehung(k):
        w = k * math.pi / 8 + .2; ax = (.48, .62, .62); c, s_ = math.cos(w), math.sin(w); a, b, d = ax; l = math.sqrt(a * a + b * b + d * d); a, b, d = a / l, b / l, d / l
        return ((c + a * a * (1 - c), a * b * (1 - c) - d * s_, a * d * (1 - c) + b * s_), (b * a * (1 - c) + d * s_, c + b * b * (1 - c), b * d * (1 - c) - a * s_), (d * a * (1 - c) - b * s_, d * b * (1 - c) + a * s_, c + d * d * (1 - c)))
    def brocken(k, x, y):
        R = drehung(k); H = (.80, .52, .40); hell = tr = 0
        for sy in range(3):
            for sx in range(3):
                px, py = ((x + (sx + .5) / 3) - 8) / 8 * 1.02, (8 - (y + (sy + .5) / 3)) / 8 * 1.02; o = [px, py, 4]; v = [0, 0, -1]
                lo = [sum(R[j][i] * o[j] for j in range(3)) for i in range(3)]; lv = [sum(R[j][i] * v[j] for j in range(3)) for i in range(3)]; t0, t1, ach = -9, 99, 0
                for i in range(3):
                    if abs(lv[i]) < 1e-6:
                        if abs(lo[i]) > H[i]: t1 = -99
                        continue
                    a, b = (-H[i] - lo[i]) / lv[i], (H[i] - lo[i]) / lv[i]
                    if a > b: a, b = b, a
                    if a > t0: t0, ach = a, i
                    t1 = min(t1, b)
                if t0 < t1:
                    vz = -1 if lv[ach] > 0 else 1; n = [R[j][ach] * vz for j in range(3)]; tr += 1; hell += .42 + .58 * max(0, n[0] * -.35 + n[1] * .75 + n[2] * .5) + .05 * n3(x * 2 + k * 5, y * 2)
        if not tr: return 0
        return int(max(0, min(15, hell / tr * 15.5))) << 4 | min(15, round(tr / 9 * 15))
    aus.append("static const uint8_t bild_brocken[2048] __attribute__((aligned(16))) = {" + ",".join(str(brocken(k, x, y)) for y in range(16) for k in range(8) for x in range(16)) + "};")
    if len(sys.argv) > 2:      # Vorschau der Teilchenbilder: Wolken, Flammen, Splitter untereinander
        z3 = [[wolke(k, x, y) for k in range(4) for x in range(N)] for y in range(N)] + [[flamme(k, x, y) for k in range(4) for x in range(N)] for y in range(N)] + [[(lambda v: (v >> 4) * 17 if v & 15 > 7 else 40)(brocken(k, x, y)) for k in range(8) for x in range(16)] for y in range(16)]
        Path(sys.argv[2]).write_bytes(b"P5 128 80 255\n" + bytes(max(0, min(255, v)) for r in z3 for v in r))
    aus.append("static const uint16_t bild_baum[2048] __attribute__((aligned(16))) = {" + ",".join(hex(c16(*baum(x, y))) for y in range(64) for x in range(32)) + "};")
    # Himmel: Wolkenstreifen 128x64 I4, Stadt 128x32 I4 (0 leer, sonst Tiefe)
    z = random.Random(3); gg = {}
    def h2(i, j, w): return gg.setdefault((i % w, j, w), z.random())
    def fr(x, y):
        s = 0; a = .5
        for w in (4, 8, 16, 32):
            u, v = x / 128 * w, y / 64 * w * 1.6; i, j = math.floor(u), math.floor(v); fu, fv = u - i, v - j; fu = fu * fu * (3 - 2 * fu); fv = fv * fv * (3 - 2 * fv)
            s += a * ((h2(i, j, w) * (1 - fu) + h2(i + 1, j, w) * fu) * (1 - fv) + (h2(i, j + 1, w) * (1 - fu) + h2(i + 1, j + 1, w) * fu) * fv); a *= .55
        return s
    wol = [[max(0, min(15, int((fr(x, y) - .47) * 46 * math.sin(math.pi * min(1, (y + 1) / 63)) ** .6))) for x in range(128)] for y in range(64)]
    st = [[0] * 128 for _ in range(32)]
    for tief, seed, hmin, hmax in ((6, 1, 12, 27), (12, 4, 3, 17)):
        z2 = random.Random(seed); x = 0
        while x < 128:
            b = z2.randint(5, 12); h = z2.randint(hmin, hmax) if z2.random() < .85 else 3; art = z2.random()
            for i in range(b):
                hh = h + (max(0, 4 - abs(i - b // 2)) if art < .3 else 0) + (6 if art > .85 and i == b // 2 else 0)
                for j in range(min(31, hh)):
                    if x + i < 128: st[31 - j][x + i] = tief - (4 if tief == 12 and i % 2 == 1 and j % 3 == 1 and j < hh - 2 and z2.random() < .35 else 0)
            x += b
    for name, f in (("wolken", wol), ("stadt", st)):
        aus.append(f"static const uint8_t bild_{name}[{len(f) * 64}] __attribute__((aligned(16))) = {{" + ",".join(str(z_[x] << 4 | z_[x + 1]) for z_ in f for x in range(0, 128, 2)) + "};")
    stoffe_kleid.bilder(Z / "bilder.bin", baum, st, c16)
    (Path(__file__).parent / "../quelle/stoffe_daten.h").write_text("\n".join(aus) + "\n")
    if len(sys.argv) > 1:
        F, SP = 3, 6; zeilen = (len(bild) + SP) // SP; W, H = SP * 64 * F // 1, zeilen * 64 * F
        px = bytearray(W * H * 3)
        for k in range(len(bild) + 1):
            for y in range(64 * F):
                for x in range(64 * F):
                    u, v = x // F, y // F
                    if k < len(bild): p, r = bild[k]; c = (20, 14, 12) if r[v % 32][u % 32] and u >= 32 else p[v % 32][u % 32]
                    else: c, a = baum(u // 2, v); c = c if a else (150, 180, 220)
                    o = ((k // SP * 64 * F + y) * W + k % SP * 64 * F + x) * 3; px[o:o + 3] = bytes(int(max(0, min(255, q))) for q in c)
        def ch(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
        Path(sys.argv[1]).write_bytes(b"\x89PNG\r\n\x1a\n" + ch(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)) + ch(b"IDAT", zlib.compress(b"".join(b"\0" + px[y * W * 3:(y + 1) * W * 3] for y in range(H)))) + ch(b"IEND", b""))


main()
