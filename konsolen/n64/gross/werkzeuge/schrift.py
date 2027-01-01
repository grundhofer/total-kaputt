#!/usr/bin/env python3
"""Schrift und Bildzeichen, alles selbst gezeichnet. Schreibt quelle/schrift_daten.h. Aufruf: python3 schrift.py [vorschau.png]
klein: 8x8 mit einem Punkt dunklem Rand (10x10, IA4). gross: dasselbe auf 16x16 geglaettet (Scale2x), Rand 2 (20x20, IA4)."""
import math, struct, sys, zlib
from pathlib import Path
G = {}
def z(name, *zeilen): assert len(zeilen) == 8 and all(len(q) <= 8 for q in zeilen), name; G[name] = [[c == '#' for c in q.ljust(8, '.')] for q in zeilen]
z('A', '........', '..###...', '.##.##..', '##...##.', '##...##.', '#######.', '##...##.', '##...##.')
z('B', '........', '######..', '##...##.', '##...##.', '######..', '##...##.', '##...##.', '######..')
z('C', '........', '.#####..', '##...##.', '##......', '##......', '##......', '##...##.', '.#####..')
z('D', '........', '#####...', '##..##..', '##...##.', '##...##.', '##...##.', '##..##..', '#####...')
z('E', '........', '#######.', '##......', '##......', '#####...', '##......', '##......', '#######.')
z('F', '........', '#######.', '##......', '##......', '#####...', '##......', '##......', '##......')
z('G', '........', '.#####..', '##...##.', '##......', '##.####.', '##...##.', '##...##.', '.######.')
z('H', '........', '##...##.', '##...##.', '##...##.', '#######.', '##...##.', '##...##.', '##...##.')
z('I', '........', '######..', '..##....', '..##....', '..##....', '..##....', '..##....', '######..')
z('J', '........', '...####.', '.....##.', '.....##.', '.....##.', '##...##.', '##...##.', '.#####..')
z('K', '........', '##...##.', '##..##..', '##.##...', '####....', '#####...', '##.###..', '##..###.')
z('L', '........', '##......', '##......', '##......', '##......', '##......', '##......', '######..')
z('M', '........', '##...##.', '###.###.', '#######.', '##.#.##.', '##...##.', '##...##.', '##...##.')
z('N', '........', '##...##.', '###..##.', '####.##.', '##.####.', '##..###.', '##...##.', '##...##.')
z('O', '........', '.#####..', '##...##.', '##...##.', '##...##.', '##...##.', '##...##.', '.#####..')
z('P', '........', '######..', '##...##.', '##...##.', '######..', '##......', '##......', '##......')
z('Q', '........', '.#####..', '##...##.', '##...##.', '##...##.', '##.####.', '##..##..', '.###.##.')
z('R', '........', '######..', '##...##.', '##...##.', '######..', '##.##...', '##..##..', '##...##.')
z('S', '........', '.#####..', '##...##.', '##......', '.#####..', '.....##.', '##...##.', '.#####..')
z('T', '........', '######..', '..##....', '..##....', '..##....', '..##....', '..##....', '..##....')
z('U', '........', '##...##.', '##...##.', '##...##.', '##...##.', '##...##.', '##...##.', '.#####..')
z('V', '........', '##...##.', '##...##.', '##...##.', '##...##.', '.##.##..', '..###...', '...#....')
z('W', '........', '##...##.', '##...##.', '##...##.', '##.#.##.', '#######.', '###.###.', '##...##.')
z('X', '........', '##...##.', '.##.##..', '..###...', '..###...', '..###...', '.##.##..', '##...##.')
z('Y', '........', '##..##..', '##..##..', '##..##..', '.####...', '..##....', '..##....', '..##....')
z('Z', '........', '#######.', '....###.', '...###..', '..###...', '.###....', '###.....', '#######.')
z('[', '.##.##..', '........', '..###...', '.##.##..', '##...##.', '#######.', '##...##.', '##...##.')
z('\\', '.##.##..', '........', '.#####..', '##...##.', '##...##.', '##...##.', '##...##.', '.#####..')
z(']', '.##.##..', '........', '##...##.', '##...##.', '##...##.', '##...##.', '##...##.', '.#####..')
z('!', '........', '.##.....', '.##.....', '.##.....', '.##.....', '.##.....', '........', '.##.....')
z('%', '........', '##...##.', '##..##..', '...##...', '..##....', '.##.....', '##..##..', '#...##..')
z("'", '........', '.##.....', '.##.....', '.#......', '........', '........', '........', '........')
z('(', '........', '..##....', '.##.....', '##......', '##......', '##......', '.##.....', '..##....')
z(')', '........', '##......', '.##.....', '..##....', '..##....', '..##....', '.##.....', '##......')
z('+', '........', '........', '..##....', '..##....', '######..', '..##....', '..##....', '........')
z(',', '........', '........', '........', '........', '........', '.##.....', '.##.....', '.#......')
z('-', '........', '........', '........', '........', '#####...', '........', '........', '........')
z('.', '........', '........', '........', '........', '........', '........', '.##.....', '.##.....')
z('/', '........', '.....##.', '....##..', '...##...', '..##....', '.##.....', '##......', '#.......')
z('0', '........', '.#####..', '##...##.', '##..###.', '##.#.##.', '###..##.', '##...##.', '.#####..')
z('1', '........', '..##....', '.###....', '..##....', '..##....', '..##....', '..##....', '######..')
z('2', '........', '.#####..', '##...##.', '....###.', '..####..', '.####...', '###.....', '#######.')
z('3', '........', '######..', '....##..', '...##...', '..####..', '.....##.', '##...##.', '.#####..')
z('4', '........', '...###..', '..####..', '.##.##..', '##..##..', '#######.', '....##..', '....##..')
z('5', '........', '######..', '##......', '######..', '.....##.', '.....##.', '##...##.', '.#####..')
z('6', '........', '..####..', '.##.....', '##......', '######..', '##...##.', '##...##.', '.#####..')
z('7', '........', '#######.', '##...##.', '....##..', '...##...', '..##....', '..##....', '..##....')
z('8', '........', '.#####..', '##...##.', '##...##.', '.#####..', '##...##.', '##...##.', '.#####..')
z('9', '........', '.#####..', '##...##.', '##...##.', '.######.', '.....##.', '....##..', '.####...')
z(':', '........', '........', '.##.....', '.##.....', '........', '.##.....', '.##.....', '........')
z('?', '........', '.#####..', '##...##.', '....###.', '...###..', '..###...', '........', '..###...')
z('$', '........', '..####..', '.##..##.', '#####...', '.##.....', '#####...', '.##..##.', '..####..')      # Eurozeichen
REIHE = "ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]!%'()+,-./0123456789:?$"
def breit(g): xs = [x for r in g for x, v in enumerate(r) if v]; return max(xs) + 1
def scale2x(g):
    h, w = len(g), len(g[0]); p = lambda y, x: g[y][x] if 0 <= y < h and 0 <= x < w else False; o = [[False] * (2 * w) for _ in range(2 * h)]
    for y in range(h):
        for x in range(w):
            c, a, b, l, r = p(y, x), p(y - 1, x), p(y + 1, x), p(y, x - 1), p(y, x + 1); e = [c] * 4
            if a != b and l != r: e = [l if l == a else c, r if a == r else c, l if l == b else c, r if b == r else c]
            o[2 * y][2 * x], o[2 * y][2 * x + 1], o[2 * y + 1][2 * x], o[2 * y + 1][2 * x + 1] = e
    return o
def rand(g, n):
    """Rand ringsum; Rueckgabe: 4-Bit-Werte IA4 (3 Helligkeit, 1 Deckung). Unten etwas dunkler"""
    h, w = len(g), len(g[0]); H, W = h + 2 * n, w + 2 * n; o = [[0] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            i, j = y - n, x - n; voll = 0 <= i < h and 0 <= j < w and g[i][j]
            nah = any(0 <= i + a < h and 0 <= j + b < w and g[i + a][j + b] for a in range(-n, n + 1) for b in range(-n, n + 1) if a * a + b * b <= n * n + 1)
            o[y][x] = (7 if i < h * .62 else 6 if i < h * .8 else 5) << 1 | 1 if voll else 1 if nah else 0
    return o
# ---- Farbbilder RGBA16, 4x4-fach abgetastet ----
def bild(w, h, f, s=4):
    o = []
    for y in range(h):
        for x in range(w):
            r = g = b = n = 0
            for i in range(s):
                for j in range(s):
                    c = f(x + (j + .5) / s, y + (i + .5) / s)
                    if c: r += c[0]; g += c[1]; b += c[2]; n += 1
            o.append(((int(r / n) >> 3) << 11 | (int(g / n) >> 3) << 6 | (int(b / n) >> 3) << 1 | 1) if n * 2 >= s * s else 0)
    return o
def rechteck(x, y, a, b, c, d): return a <= x < c and b <= y < d
def drin(x, y, p):
    i = False
    for (a, b), (c, d) in zip(p, p[1:] + p[:1]):
        if (b > y) != (d > y) and x < (c - a) * (y - b) / (d - b) + a: i = not i
    return i
def stern_f(voll, m=8, R=7.6):
    P = [(m + (R if k % 2 == 0 else R * .44) * math.sin(k * math.pi / 5), m + .5 - (R if k % 2 == 0 else R * .44) * math.cos(k * math.pi / 5)) for k in range(10)]
    I = [(m + (x - m) * .74, m + .5 + (y - m - .5) * .74) for x, y in P]
    def f(x, y):
        if not drin(x, y, P): return None
        if not drin(x, y, I): return (120, 66, 10) if voll else (70, 66, 74)
        return ((255, 236, 120) if y < m else (255, 190, 40)) if voll else (34, 32, 40)
    return f
def knopf(farbe, zeichen, eckig=False, pfeil=None):
    """14 x 12: Taste des N64-Controllers mit Buchstabe oder Pfeil"""
    g = G.get(zeichen); w = breit(g) if g else 0
    def f(x, y):
        dx, dy = x - 7, y - 6
        ok = (abs(dx) < 6.8 and abs(dy) < 5.8 and (abs(dx) < 5.8 or abs(dy) < 4.8)) if eckig else dx * dx / 40 + dy * dy / 34 < 1
        if not ok: return None
        innen = (abs(dx) < 5.9 and abs(dy) < 4.9) if eckig else dx * dx / 30 + dy * dy / 25 < 1
        if not innen: return tuple(v * .35 for v in farbe)
        if g:
            i, j = int(y - 2), int(math.floor(x - (7 - w / 2)))
            if 0 <= i < 8 and 0 <= j < 8 and g[i][j]: return (255, 255, 250)
        if pfeil:
            for (a, b) in pfeil:                       # Dreieck in Richtung a, b
                u, v = dx * a + dy * b, abs(dx * b - dy * a)
                if .6 < u < 4.6 and v < (4.6 - u) * .85: return (60, 40, 0)
        h = 1.12 if dy < -1 else .92
        return tuple(min(255, v * h) for v in farbe)
    return f
GELB, GRAU = (250, 206, 40), (134, 136, 150)
KN = [knopf((52, 96, 224), 'A'), knopf(GRAU, 'Z', True), knopf((40, 156, 76), 'B'), knopf(GELB, None, pfeil=[(0, -1)]), knopf(GRAU, 'R', True), knopf(GELB, None, pfeil=[(-1, 0), (1, 0)]), knopf(GELB, None, pfeil=[(0, 1)]), knopf((214, 44, 40), 'S')]
def hammer(x, y):
    dx, dy = x - 12, y - 12; u, v = (dx + dy) * .7071, (dx - dy) * .7071      # u entlang des Stiels nach unten rechts
    if -4 < v - 0 < 4 and False: return None
    if abs(v) < 1.6 and -5 < u < 12: return (178, 116, 62) if v < .3 else (120, 74, 40)
    if -10.5 < u < -4 and abs(v) < 7.6: return (226, 228, 236) if u < -8.6 else (168, 170, 184) if v < 4.6 else (128, 130, 146)
    return None
def kanone(x, y):
    if (x - 9) ** 2 + (y - 17.5) ** 2 < 25: return (92, 58, 34) if (x - 9) ** 2 + (y - 17.5) ** 2 > 12 else (150, 100, 56) if (x - 9) ** 2 + (y - 17.5) ** 2 > 3 else (60, 40, 26)
    dx, dy = x - 9, y - 13; u, v = dx * .87 - dy * .5, dx * .5 + dy * .87
    if -6 < u < 14.5 and abs(v) < (4.4 if u < 0 else 3.6 if u < 11.5 else 4.6): return (110, 112, 126) if v < -1.2 else (66, 68, 82) if v < 2 else (42, 42, 54)
    if (x + 0) ** 2 and (x - 20.5) ** 2 + (y - 19.5) ** 2 < 8: return (70, 72, 86) if y > 19 else (120, 122, 138)
    return None
def ladung(x, y):
    if 3 <= x < 21 and 8 <= y < 21:
        if 13 <= y < 16: return (36, 34, 40)
        k = (x - 3) % 6; return (150, 24, 18) if k < 1 or k > 5 else (255, 120, 90) if k < 2.4 else (222, 48, 34)
    if abs(x - (12 + 3 * math.sin((8 - y) * .7))) < .9 and 2 < y < 8: return (230, 214, 170)
    if (x - 13.5) ** 2 + (y - 2.4) ** 2 < 4.6: return (255, 226, 90)
    return None
def icon_rand(f):
    def g(x, y):
        c = f(x, y)
        if c: return c
        for a, b in ((1.1, 0), (-1.1, 0), (0, 1.1), (0, -1.1)):
            if f(x + a, y + b): return (22, 16, 22)
        return None
    return g
BILDER = [('knopf', 14, 12, KN), ('stern', 16, 16, [stern_f(True), stern_f(False)]), ('stern_gross', 32, 32, [stern_f(True, 16, 15.2), stern_f(False, 16, 15.2)]), ('werkzeug', 24, 24, [icon_rand(hammer), icon_rand(kanone), icon_rand(ladung)])]
def main():
    aus = ['/* Erzeugt von werkzeuge/schrift.py. Nicht von Hand aendern. */', '#pragma once', '#include <stdint.h>', f'enum {{ ZEICHEN = {len(REIHE)} }};']
    def c(s): return {"'": "\\'", '\\': '\\\\'}.get(s, s)
    aus.append('static const char ZEICHEN_REIHE[ZEICHEN + 1] = "' + ''.join(c(q) if q != "'" else "'" for q in REIHE) + '";')
    aus.append('static const uint8_t ZEICHEN_BREIT[ZEICHEN] = {' + ','.join(str(breit(G[q])) for q in REIHE) + '};')
    klein, gross = [rand(G[q], 1) for q in REIHE], [rand(scale2x(G[q]), 2) for q in REIHE]
    atlas = [[0] * 128 for _ in range(60)]
    for i, g in enumerate(klein):
        for y in range(10):
            for x in range(10): atlas[i // 12 * 10 + y][i % 12 * 10 + x] = g[y][x]
    p4 = lambda w: [w[i] << 4 | w[i + 1] for i in range(0, len(w), 2)]
    aus.append('static const uint8_t schrift_klein[60][64] __attribute__((aligned(16))) = {' + ','.join('{' + ','.join(map(str, p4(r))) + '}' for r in atlas) + '};')
    aus.append('static const uint8_t schrift_gross[ZEICHEN][20][16] __attribute__((aligned(16))) = {' + ','.join('{' + ','.join('{' + ','.join(map(str, p4(r + [0] * 12))) + '}' for r in g) + '}' for g in gross) + '};')
    vor = []
    for name, w, h, fs in BILDER:
        W = (w + 3) & ~3; d = [bild(w, h, f) for f in fs]; vor += [(w, h, q) for q in d]
        aus.append(f'enum {{ B_{name.upper()}_B = {w}, B_{name.upper()}_H = {h}, B_{name.upper()}_Z = {W} }};')
        aus.append(f'static const uint16_t b_{name}[{len(fs)}][{h}][{W}] __attribute__((aligned(16))) = {{' + ','.join('{' + ','.join('{' + ','.join(map(hex, q[y * w:(y + 1) * w] + [0] * (W - w))) + '}' for y in range(h)) + '}' for q in d) + '};')
    (Path(__file__).parent / '../quelle/schrift_daten.h').write_text('\n'.join(aus) + '\n')
    if len(sys.argv) > 1:
        F, W, H = 3, 330, 250; px = [[(70, 90, 120)] * W for _ in range(H)]
        def male(x0, y0, w, h, f):
            for y in range(h):
                for x in range(w):
                    q = f(x, y)
                    if q and y0 + y < H and x0 + x < W: px[y0 + y][x0 + x] = q
        ia = lambda g: lambda x, y: (g[y][x] >> 1) * 36 and ((g[y][x] >> 1) * 36,) * 3 if g[y][x] >> 1 else (0, 0, 0) if g[y][x] & 1 else None
        for k, t in enumerate(["AUF VIER BEINEN: 100 %", "NUR EINE Z]NDUNG (70)", "GEFALLEN 45/89 KOSTEN 23", "ZUR]CKNEHMEN? R]TTELN!", "SCHORNSTEIN L[RM H\\HE", "QUARX WEJK + 6,7.8-9'"]):
            x = 4
            for q in t:
                if q == ' ': x += 5; continue
                male(x, 4 + k * 12, 10, 10, ia(klein[REIHE.index(q)])); x += breit(G[q]) + 1
        for k, t in enumerate(["HAUS GEFALLEN", "ES STEHT NOCH", "DER SCHORNSTEIN", "M]D [\\ 0123456789"]):
            x = 4
            for q in t:
                if q == ' ': x += 10; continue
                male(x, 80 + k * 22, 20, 20, ia(gross[REIHE.index(q)])); x += breit(G[q]) * 2 + 2
        x = 4
        for w, h, q in vor: male(x, 172 if h < 32 else 200, w, h, lambda a, b: ((q[b * w + a] >> 11) * 8, (q[b * w + a] >> 6 & 31) * 8, (q[b * w + a] >> 1 & 31) * 8) if q[b * w + a] & 1 else None); x += w + 4
        roh = b''.join(b'\0' + b''.join(bytes(v) for v in r for _ in range(F)) for r in px for _ in range(F))
        ch = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
        Path(sys.argv[1]).write_bytes(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', W * F, H * F, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(roh)) + ch(b'IEND', b''))
main()
