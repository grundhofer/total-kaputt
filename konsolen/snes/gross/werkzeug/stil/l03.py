"""Level 3 Fabrikschlot: heller Ziegel, weisser Ring, russige Muendung. Werkhof im Abendrot."""
from stil.basis import *
FARBE_A = [(112,58,44), (160,92,60), (208,138,86), (240,184,120), (255,222,166)]
FARBE_B = [(70,40,40), (108,62,54), (150,92,70), (196,136,96)]
FARBE_C = [(68,60,74), (104,94,104), (150,138,138), (244,230,214)]
DUNKEL, HELL = (28,18,34), (255,232,190)
LICHT = ((1, .94, .90), (4, 0, 0)); SCHATTEN = ((.46, .40, .60), (12, 4, 30))
SAND = [(84,46,54), (124,66,62), (168,94,76), (204,132,96), (236,178,128)]
GRUEN = [(52,54,44), (78,80,50), (112,108,62), (156,142,82)]
RUF = [(48,44,60), (72,68,84), (102,96,110), (146,136,140)]
FERN = [(96,52,72), (122,66,78), (150,82,82), (182,104,86), (80,44,68), (110,56,72), (140,70,74), (74,44,62), (98,58,64),
        (160,70,80), (66,36,62), (92,46,68), (130,60,76), (44,26,50), (255,196,96)]
HIMMEL = ((0, (52, 36, 88)), (18, (104, 44, 98)), (36, (178, 58, 82)), (54, (236, 104, 62)), (74, (255, 178, 84)), (208, (255, 190, 104)))
STAUBTON = (1.0, .92, .86)
ROLLEN = {WAND3: (ST_STEIN, S_STEIN), DECK_Z: (ST_BAHN, S_STEIN), WAND2: (ST_ZIEGEL, S_MAUER)}
OBEN_WIE = {WAND2: WAND}
def zelle(k):
    if k.y == 6: return WAND3                                   # weisser Ring
    return WAND2 if k.y == 0 else WAND
def dach(h): h.kante(6, 9, 3, 6, 8)
def tex(a, fl, u, v, drin):
    if a == WAND3: return 13 if v not in (0, 7) else 12
    if a == DECK_Z: return (14 if v < 3 else 10 if v < 5 and (u + v) % 3 else ziegel(A, u, v, a, 1)) if fl else 14 if (u + v) % 5 else 10
    if a == WAND2: return quader(C, u, v, a, 1) if fl else 12
    return ziegel(A, u, v, a, 2, 1) if fl else 3
def boden(x, d):
    if d in (13, 15): return 'gleis', (1, 0)
    if d in (12, 14, 16): return 'kies', 0
    if 5 <= x <= 12 and 2 <= d <= 9: return 'platte', 0
    if x in (15, 16): return 'platte', 0
    return 'kies', 0
HAEUSER = ((-9, 2, 6, 4, 3, 0), (-10, 9, 5, 4, 2, 1), (-1, -8, 6, 3, 3, 1), (7, -8, 5, 4, 2, 0), (14, -7, 5, 4, 3, 1), (21, -3, 4, 5, 2, 0))
def fern_haus(was, art, u, v, fl):
    if was[0] == 'dach': return (3 if u % 8 < 4 else 1) if fl == OBEN else 2 if fl == LINKS else 5
    return 15 if v in (2, 3) and u % 4 in (1, 2) and was[1] & 2 else 6 if fl == LINKS else 11
DUNST = 1
def fernbild():
    z = {}; huegel(z, 70, 8, 13, 9)
    for x, h, b in ((22, 44, 5), (44, 34, 4), (92, 50, 6), (176, 40, 5), (206, 54, 6), (240, 32, 4)):      # Schlote mit Rauch
        for Y in range(76 - h, 84): rechteck(z, x - (Y + h - 76) // 26, x + b + (Y + h - 76) // 26, Y, Y, 12)
        for i in range(46):
            r = 1 + i * .16; X0 = x + b // 2 + int(i * 1.1); Y0 = 74 - h - int(i * .34)
            for Y in range(int(Y0 - r), int(Y0 + r)):
                for X in range(int(X0 - r), int(X0 + r)):
                    if 0 <= X < 256 and Y >= 0 and (i < 26 or (X + Y) & 1): z.setdefault((X, Y), 5)
    for x in range(108, 168, 12): [rechteck(z, x + i, x + i, 72 - i // 2 - 6, 84, 11) for i in range(12)]      # Sheddach
    return z
SPERRE = 0; REQ_BODEN = {'kies', 'platte'}; REQ_ZAHL = 3
REQ_ORTE = ((10, 116), (216, 168), (30, 172), (222, 124), (120, 178))
BAUM = [(44,30,40), (84,50,44), (130,78,56), (178,116,74), (216,160,104), (244,206,150), (60,56,72), (96,90,104), (142,134,142), (24,18,30), (44,60,96), (120,40,40), (180,66,46), (230,120,60), (255,220,150)]
def requisit(x, y):                                             # Stapel Faesser
    for i, (cx, cy) in enumerate(((16, 8), (9, 16), (22, 16))):
        if abs(x - cx) < 6 and cy - 2 <= y < cy + 12:
            if y < cy + 1 and ((x - cx) / 5.8) ** 2 + ((y - cy) / 2.6) ** 2 < 1: return 9 if abs(y - cy) + abs(x - cx) > 2 else 7
            if y >= cy: q = x - cx; return 12 if (y - cy) in (3, 8) else (14 if q < -3 else 13 if q < 1 else 12 if q < 4 else 2)
    return 0
