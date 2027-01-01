"""Level 10 Wasserturm: tuerkiser Kessel mit weissem Wellenband, silberblaues Kegeldach, Betonbeine. Werkgelaende am Tag."""
from stil.basis import *
FARBE_A = [(10,70,84), (18,108,120), (40,152,156), (104,200,192), (196,240,226)]
FARBE_B = [(56,72,104), (90,112,146), (138,164,192), (204,224,236)]
FARBE_C = [(104,84,78), (150,122,108), (196,164,142), (238,216,192)]
SCHATTEN = ((.50, .50, .70), (6, 6, 26)); MAUER = ST_LATTE
SAND = [(110,56,46), (152,78,58), (196,110,78), (226,150,106), (246,194,150)]
GRUEN = [(54,74,48), (84,106,58), (122,142,72), (170,184,98)]
RUF = [(66,62,76), (94,90,104), (128,124,134), (172,168,172)]
FERN = [(134,146,162), (156,168,178), (182,190,194), (210,214,210), (112,126,146), (120,92,90), (150,114,104), (90,112,92), (126,146,110),
        (140,160,170), (128,142,160), (150,164,178), (174,186,194), (70,78,98), (255,248,220)]
HIMMEL = ((0, (72, 136, 196)), (34, (136, 184, 218)), (58, (200, 220, 224)), (74, (240, 236, 214)), (208, (240, 236, 214)))
BAND_ROT = {1: 14, 7: 3, 4: 5}
ROLLEN = {WAND3: (ST_STEIN, S_STEIN), HOLZ: (ST_LATTE, S_MAUER), HOLZ2: (ST_LATTE, S_MAUER), WAND: (ST_STEIN, S_STEIN)}
def zelle(k):
    if k.y < 3: return WAND3
    if k.y == 3: return SIMS if k.seite else BETON
    if k.s == 1: return WAND
    if k.y > 5: return DACH
    return HOLZ2 if k.y == 5 and k.seite else HOLZ
def dach(h): h.walm(2, 7, 2, 7, 6); h.walm(3, 6, 3, 6, 7); h.walm(4, 5, 4, 5, 8)
def tex(a, fl, u, v, drin):
    if a == WAND3: return (13 if v == 7 else ziegel(C, u, v, a, 1)) if fl else 12
    if a == SIMS: return (13 if v < 2 else 12 if v < 6 else 10) if fl else 12
    if a == HOLZ2 and fl:                                       # weisse Welle
        y = 4 + 1.8 * math.sin(u * math.pi / 4); return 15 if abs(v - y) < 1.5 else 5 if v < y and v > y - 2.6 else 2 if v > 6 else 3
    if a == HOLZ: return (1 if u == 7 else 4 if u == 0 else 2 if v == 7 else 3) if fl else 3      # Kesselbleche
    if a == DACH: return falz(B, u / 8, v / 8)
    return beton(C, u, v, a, 1)
def tapete(u, v, raum): return 7 if v == 7 else 11 if v % 4 else 12
def deckung(p, q, seite, r): return falz(B, p, q)
def boden(x, d):
    if d in (13, 14, 15): return 'asphalt', rnd(x, d) & 1
    if x in (15, 16): return 'gleis', (0, 1)
    if 1 <= x <= 10 and 1 <= d <= 10: return 'platte', 0
    return ('wiese', rnd(x, d, 3) % 3) if rnd(x // 3, d // 3, 8) > 120 else ('kies', 0)
HAEUSER = ((-9, 4, 6, 4, 3, 0), (-1, -8, 5, 3, 2, 1), (6, -8, 5, 4, 3, 0), (14, -7, 5, 4, 2, 1))
def fern_haus(was, art, u, v, fl):
    if was[0] == 'dach': return (4 if u % 8 < 5 else 2) if fl == OBEN else 3 if fl == LINKS else 1
    return 14 if v in (2, 3) and u % 4 in (1, 2) else 7 if fl == LINKS else 6
DUNST = 1
def fernbild():
    z = {}; huegel(z, 68, 10, 13, 3)
    for x, h in ((30, 40), (40, 34), (214, 44)): rechteck(z, x, x + 4, 76 - h, 84, 12); rechteck(z, x, x + 4, 78 - h, 80 - h, 6)
    for x, r in ((74, 9), (96, 9), (176, 11)):                  # Kugelbehaelter
        for Y in range(66 - r, 66 + r):
            for X in range(x - r, x + r + 1):
                if (X - x) ** 2 + (Y - 66) ** 2 < r * r: z[X, Y] = 13 if X < x else 12
        rechteck(z, x - r + 2, x - r + 3, 66, 82, 14); rechteck(z, x + r - 3, x + r - 2, 66, 82, 14)
    rechteck(z, 110, 160, 70, 71, 12); rechteck(z, 0, 255, 78, 80, 8); return z
SPERRE = 1; REQ_BODEN = {'wiese', 'kies'}
REQ_ORTE = ((6, 100), (220, 156), (20, 174), (196, 172), (230, 108), (150, 180), (2, 140))
