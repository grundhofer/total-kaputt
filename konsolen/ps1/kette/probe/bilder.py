#!/usr/bin/env python3
"""Erzeugt daten.h: Texturen (64x64, 4 Bit), Paletten, Schrift 4x6 und ein Geraeusch. Alles gerechnet, keine fremden Bilder."""
import random, sys
random.seed(7)
W = 64
pix = [[0] * W for _ in range(W)]

def kachel(kx, ky, f):
    for y in range(16):
        for x in range(16):
            pix[ky * 16 + y][kx * 16 + x] = f(x, y)

def ziegel(x, y):
    reihe = y // 4
    if y % 4 == 3 or (x + (4 if reihe % 2 else 0)) % 8 == 7:
        return 2 + random.randint(0, 1)
    return 8 + (reihe * 3 + (x + (4 if reihe % 2 else 0)) // 8) % 3 + random.randint(-1, 1) + (2 if y % 4 == 0 else 0)

def beton(x, y):
    return 9 + random.randint(-1, 1) + (2 if y == 0 or x == 0 else 0) - (4 if y == 15 or x == 15 else 0)

def fenster(x, y):
    if x in (0, 1, 14, 15) or y in (0, 1, 14, 15): return 13
    if x in (7, 8) or y == 7: return 12
    return 3 + (3 if (x + y) % 11 < 3 else 0)

def staub(x, y):
    r = ((x - 7.5) ** 2 + (y - 7.5) ** 2) ** 0.5
    return max(0, min(15, int((8 - r) * 2.2 + random.uniform(-1.5, 1.5))))

kachel(0, 0, ziegel); kachel(1, 0, beton); kachel(2, 0, fenster); kachel(3, 0, staub)

# Schrift 3x5, je Zeichen 15 Punkte zeilenweise
G = """0 111101101101111
1 010110010010111
2 111001111100111
3 111001111001111
4 101101111001001
5 111100111001111
6 111100111101111
7 111001010010010
8 111101111101111
9 111101111001111
A 010101111101101
B 110101110101110
C 011100100100011
D 110101101101110
E 111100110100111
F 111100110100100
G 011100101101011
H 101101111101101
I 111010010010111
J 001001001101010
K 101101110101101
L 100100100100111
M 101111111101101
N 110101101101101
O 010101101101010
P 110101110100100
Q 010101101110011
R 110101110101101
S 011100010001110
T 111010010010010
U 101101101101111
V 101101101101010
W 101101111111101
X 101101010101101
Y 101101010010010
Z 111001010100111"""
for z in G.splitlines():
    c, b = z.split()
    n = ord(c) - 48 if c.isdigit() else ord(c) - 55
    ox, oy = (n % 16) * 4, 16 + (n // 16) * 6
    for i, p in enumerate(b):
        if p == '1': pix[oy + i // 3][ox + i % 3] = 15

def farbe(r, g, b, durch=0):
    return (r >> 3) | (g >> 3) << 5 | (b >> 3) << 10 | durch << 15

def rampe(a, b, durch=0, null=False):
    p = [farbe(*[int(a[k] + (b[k] - a[k]) * i / 15) for k in range(3)], durch) | (0 if durch else 0x8000 if i == 0 else 0) for i in range(16)]
    if null: p[0] = 0
    return p

pal = [rampe((60, 30, 25), (235, 130, 95)), rampe((40, 42, 48), (215, 212, 200)), rampe((20, 40, 70), (190, 215, 235)),
       rampe((0, 0, 0), (120, 105, 90), 1, True), rampe((0, 0, 0), (255, 255, 255), 0, True), rampe((30, 40, 25), (150, 170, 95))]

def liste(name, typ, werte, je=12):
    z = [", ".join(f"0x{w:x}" for w in werte[i:i + je]) for i in range(0, len(werte), je)]
    return f"static const {typ} {name}[{len(werte)}] = {{\n  " + ",\n  ".join(z) + "\n};\n"

worte = []
for y in range(W):
    for x in range(0, W, 4):
        worte.append(sum(pix[y][x + i] << (4 * i) for i in range(4)))
# ein Block Rauschen (28 Werte), endlos wiederholt; der Rauschgenerator der SPU ersetzt ihn ohnehin
adpcm = [0x04, 0x07] + [random.randint(0, 255) for _ in range(14)]
aus = "/* erzeugt von bilder.py */\n#include <stdint.h>\n"
aus += liste("textur", "uint16_t __attribute__((aligned(4)))", worte)
aus += liste("paletten", "uint16_t __attribute__((aligned(4)))", [w for p in pal for w in p])
aus += liste("geraeusch", "uint8_t __attribute__((aligned(4)))", adpcm)
open(sys.argv[1], "w").write(aus)
