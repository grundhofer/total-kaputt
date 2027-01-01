#!/usr/bin/env python3
"""Zeichnet alle Kacheln, Farben und die Himmelstabelle der Probe. bilder.py ZIELORDNER"""
import math, os, random, struct, sys

ziel = sys.argv[1]
os.makedirs(ziel, exist_ok=True)
random.seed(1997)


def farbe(r, g, b):
    return (b >> 3) << 10 | (g >> 3) << 5 | r >> 3


def kacheln(bild, b, h):
    """Bild (Zeilen mit Farbnummern) -> 4bpp-Kacheln, zeilenweise."""
    aus = b''
    for ky in range(0, h, 8):
        for kx in range(0, b, 8):
            p = [bytearray(16), bytearray(16)]
            for y in range(8):
                for x in range(8):
                    c = bild[ky + y][kx + x]
                    for e in range(4):
                        if c >> e & 1:
                            p[e >> 1][y * 2 + (e & 1)] |= 0x80 >> x
            aus += bytes(p[0] + p[1])
    return aus


def leer(b, h, c=0):
    return [[c] * b for _ in range(h)]


# --- Mauerblock 16x16, drei Zustaende. Farben 1 Fuge, 2-6 Ziegel dunkel->hell, 7 Riss
def mauer(risse):
    m = leer(16, 16)
    for y in range(16):
        for x in range(16):
            reihe = y // 4
            xx = (x + (4 if reihe & 1 else 0)) % 8
            if y % 4 == 3 or xx == 7:
                c = 1
            else:
                c = 4 + random.choice((-1, 0, 0, 1))
                if y % 4 == 0:
                    c += 1
                if xx == 6:
                    c -= 1
            m[y][x] = c
    for i in range(16):                       # Blockkante, damit das Raster lesbar ist
        m[0][i] = min(6, m[0][i] + 1)
        m[15][i] = 1
    for _ in range(risse):
        x, y = random.randrange(3, 13), 0
        while y < 16:
            m[y][x] = 7
            if x + 1 < 16 and random.random() < .4:
                m[y][x + 1] = 2
            x = max(0, min(15, x + random.choice((-1, 0, 1))))
            y += 1
    return m


def boden(oben):
    m = leer(16, 16)
    for y in range(16):
        for x in range(16):
            c = random.choice((8, 8, 9))
            if oben and y < 2:
                c = 11
            elif oben and y < 4:
                c = 10
            m[y][x] = c
    return m




stadt = leer(128, 64)
x = 0
while x < 128:
    b = min(random.choice((12, 16, 20, 24)), 128 - x)
    h = random.randrange(20, 60)
    for y in range(64 - h, 64):
        for i in range(b):
            c = 2 if i < b - 2 else 1
            if y == 64 - h:
                c = 3
            if 2 < i < b - 3 and i % 4 < 2 and (y - (64 - h)) % 6 in (3, 4) and random.random() < .75:
                c = 4 if random.random() < .25 else 1
            stadt[y][x + i] = c
    x += b

vorne = kacheln(leer(8, 8), 8, 8)
for m in (mauer(0), mauer(3), boden(True), boden(False)):
    vorne += kacheln(m, 16, 16)               # Kacheln 1-4, 5-8, 9-12, 13-16
vorne += kacheln(stadt, 128, 64)              # Kacheln 17-144

# --- Sprites: Kugel 32x32 ab Kachel 0, Brocken 16x16 (4 Drehstufen) ab Spalte 4
blatt = leer(128, 32)
for y in range(32):
    for x in range(32):
        dx, dy = x - 15.5, y - 15.5
        r = math.hypot(dx, dy)
        if r < 15.5:
            nz = math.sqrt(max(0, 1 - (r / 15.6) ** 2))
            l = max(0, (-dx * .5 - dy * .62) / 15.6 + nz * .6)
            c = 1 + min(6, int(l * 6.6 + ((x + y) & 1) * .45))
            blatt[y][x] = c
for i in range(4):
    a = i * math.pi / 8
    for y in range(16):
        for x in range(16):
            dx, dy = x - 7.5, y - 7.5
            u = dx * math.cos(a) + dy * math.sin(a)
            v = dy * math.cos(a) - dx * math.sin(a)
            if abs(u) < 4.6 and abs(v) < 3.4:
                c = 10 + (1 if v < -1.6 else 0) + (1 if u < -2.5 else 0)
                if v > 2:
                    c = 9
                blatt[y][32 + i * 16 + x] = c
sprites = kacheln(blatt, 128, 32)

pal = [0] * 256
pal[0] = farbe(0, 0, 0)
for i, f in enumerate([(70, 40, 40), (96, 40, 32), (136, 56, 40), (168, 76, 52), (192, 96, 64),
                       (224, 136, 96), (24, 12, 16), (88, 64, 48), (72, 52, 40), (56, 112, 48),
                       (112, 176, 72)]):
    pal[1 + i] = farbe(*f)
for i, f in enumerate([(32, 32, 72), (48, 48, 96), (88, 80, 136), (248, 216, 120)]):
    pal[17 + i] = farbe(*f)
for i, f in enumerate([(16, 16, 24), (40, 40, 56), (64, 68, 88), (96, 104, 128), (136, 144, 168),
                       (184, 192, 208), (240, 244, 255), (0, 0, 0), (96, 40, 32), (152, 64, 44),
                       (192, 96, 64), (232, 144, 104)]):
    pal[129 + i] = farbe(*f)

# --- Himmel: je 2 Zeilen eine Mischfarbe, als HDMA-Tabelle fuer $2132
rg, bl = b'', b''
for z in range(0, 224, 2):
    t = min(1, z / 190)
    r = int(4 + 27 * t ** 1.6)
    g = int(6 + 16 * t ** 1.3)
    b = int(16 + 6 * math.sin(t * math.pi))
    rg += bytes((2, 0x20 | min(31, r), 0x40 | min(31, g)))
    bl += bytes((2, 0x80 | min(31, b)))
for name, daten in (('vorne.bin', vorne), ('sprites.bin', sprites),
                    ('farben.bin', struct.pack('<256H', *pal)),
                    ('himmel_rg.bin', rg + b'\0'), ('himmel_b.bin', bl + b'\0')):
    open(os.path.join(ziel, name), 'wb').write(daten)
    print(f'{name}: {len(daten)} Bytes')
